#include "TaskComplexGoToPointAnyMeans.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x18 matrix ptr (position at matrix+0x30, else ped+0x08),
// +0x538 intelligence ptr (vehicle scanner at +0x180),
// +0x585 bit0 in vehicle, +0x708 vehicle ptr.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtEnterCarAsDriverCtor(void* self, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtDriveToPointCtor(void* self, void* vehicle,
                         const CVector& target, float a, int32 b,
                         int32 c, float d, int32 e)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
void ExtCreateCarAndGetInCtor(void* self, const CVector& pos,
                              int32 model)
    asm("_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori");
void* ExtPointRouteNew(std::size_t size)
    asm("_ZN11CPointRoutenwEm");
void* ExtNodeRouteNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
void* ExtGetClosestVehicleInRange(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
bool ExtIsVehicleStealable(const void* vehicle, const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicle"
        "RK4CPed");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
    __attribute__((weak));
extern char vtFollowNodeRoute[]
    asm("_ZTV27CTaskComplexFollowNodeRoute")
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

const CVector& PedPos(const CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(ped) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}
bool PedInVehicle(const CPed* ped) {
    return At<uint8>(ped, 0x585) & 0x1;
}
void* PedVehicle(const CPed* ped) { return At<void*>(ped, 0x708); }

using Self = CTaskComplexGoToPointAnyMeans;

// CTaskComplexGoToPointAndStandStill (903), constructed
// inline in the original: move state at +0x18, target at
// +0x1C, radius +0x28, slow-down +0x2C, flag byte +0x30
// masked with 0xE4. The target fields are only written when
// they differ from the uninitialised allocation contents,
// and flag bit2 is only set then (quirk, TERAMATI).
CTask* MakeGoToPointAndStandStill(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtGoToPointAndStandStill
        ? static_cast<void*>(vtGoToPointAndStandStill + 0x10)
        : nullptr;
    At<int32>(task, 0x18) = self->m_iMoveState;
    At<uint8>(task, 0x30) &= 0xE4;
    if (At<float>(task, 0x1C) != self->m_vTarget.x ||
        At<float>(task, 0x20) != self->m_vTarget.y ||
        At<float>(task, 0x24) != self->m_vTarget.z ||
        At<float>(task, 0x2C) != 2.0f) {
        At<CVector>(task, 0x1C) = self->m_vTarget;
        At<float>(task, 0x28) = self->m_fTargetRadius;
        At<float>(task, 0x2C) = 2.0f;
        At<uint8>(task, 0x30) |= 0x4;
    }
    return static_cast<CTask*>(task);
}

// CTaskComplexFollowNodeRoute (906), constructed inline in
// the original with (moveState, target, targetRadius, 3, 2,
// keepNodes=false, time=-1, useBlending=true); field offsets
// per TaskComplexFollowNodeRoute.h. Flag bits 1/2/4/7 keep
// their allocation contents, bit3 is set, the rest cleared;
// m_CurrentNode.Index and the route point indices are
// untouched (only their Region is set to 0xFFFF) (quirks,
// TERAMATI).
CTask* MakeFollowNodeRoute(const Self* self) {
    void* task = ExtTaskNew(0x78);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtFollowNodeRoute
        ? static_cast<void*>(vtFollowNodeRoute + 0x10)
        : nullptr;
    At<CVector>(task, 0x18) = self->m_vTarget;
    At<int32>(task, 0x24) = self->m_iMoveState;
    At<float>(task, 0x28) = self->m_fTargetRadius;
    At<float>(task, 0x2C) = 3.0f; // slow-down distance
    At<float>(task, 0x30) = 2.0f; // height-change threshold
    At<uint16>(task, 0x34) = 0xFFFF; // start node region
    At<uint16>(task, 0x48) = 0xFFFF; // current node region
    At<int32>(task, 0x4C) = 0;       // progress
    At<int32>(task, 0x50) = -1;      // time
    At<int32>(task, 0x54) = 0;       // timer start
    At<int32>(task, 0x58) = 0;       // timer duration
    At<uint16>(task, 0x5C) = 0;      // timer active/stopped
    At<uint8>(task, 0x60) =
        (At<uint8>(task, 0x60) & 0x96) | 0x08;
    At<float>(task, 0x64) = 0.0f;
    At<float>(task, 0x68) = 0.0f;
    At<float>(task, 0x6C) = 0.0f;
    At<float>(task, 0x70) = 0.0f;
    void* pointRoute = ExtPointRouteNew(0x64);
    At<int32>(pointRoute, 0) = 0;
    At<void*>(task, 0x40) = pointRoute;
    void* nodeRoute = ExtNodeRouteNew(0x24);
    At<int32>(nodeRoute, 0) = 0;
    for (int i = 0; i < 8; ++i)
        At<uint16>(nodeRoute, 0x4 + i * 0x4) = 0xFFFF;
    At<void*>(task, 0x38) = nodeRoute;
    At<uint16>(task, 0x48) = 0xFFFF;
    At<CNodeAddress>(task, 0x34) = EmptyNodeAddress;
    return static_cast<CTask*>(task);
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

const float Self::ms_fTargetRadius = 0.5f;
const float Self::ms_fOnFootDistance = 50.0f;

Self::CTaskComplexGoToPointAnyMeans(int32 moveState,
                                    const CVector& target,
                                    float targetRadius,
                                    int32 desiredCarModel)
    : m_vTarget(target), m_iMoveState(moveState),
      m_fTargetRadius(targetRadius), m_pTargetVehicle(nullptr),
      m_iDesiredCarModel(desiredCarModel) {
    m_forceMakeCarTimer.m_iStartTime = 0;
    m_forceMakeCarTimer.m_iDuration = 0;
    m_forceMakeCarTimer.m_bIsActive = 0;
    m_forceMakeCarTimer.m_bIsStopped = 0;
}

Self::CTaskComplexGoToPointAnyMeans(int32 moveState,
                                    const CVector& target,
                                    CVehicle* vehicle,
                                    float targetRadius,
                                    int32 desiredCarModel)
    : m_vTarget(target), m_iMoveState(moveState),
      m_fTargetRadius(targetRadius), m_pTargetVehicle(vehicle),
      m_iDesiredCarModel(desiredCarModel) {
    m_forceMakeCarTimer.m_iStartTime = 0;
    m_forceMakeCarTimer.m_iDuration = 0;
    m_forceMakeCarTimer.m_bIsActive = 0;
    m_forceMakeCarTimer.m_bIsStopped = 0;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexGoToPointAnyMeans() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Timer is not copied: the ctor zeroes it (quirk).
    return new Self(m_iMoveState, m_vTarget, m_pTargetVehicle,
                    m_fTargetRadius, m_iDesiredCarModel);
}

int32 Self::GetTaskType() const { return 918; }

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 701: { // enter car as driver
        void* task = ExtTaskNew(0x70);
        ExtEnterCarAsDriverCtor(task, m_pTargetVehicle);
        return static_cast<CTask*>(task);
    }
    case 704: { // leave car
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, PedVehicle(ped), 0, 0, true, false);
        return static_cast<CTask*>(task);
    }
    case 710: { // drive to point
        void* task = ExtTaskNew(0x50);
        ExtDriveToPointCtor(task, m_pTargetVehicle, m_vTarget,
                            -1.0f, 0, -1, -1.0f, 0);
        return static_cast<CTask*>(task);
    }
    case 832: { // create car and get in
        void* task = ExtTaskNew(0x40);
        ExtCreateCarAndGetInCtor(task, PedPos(ped),
                                 m_iDesiredCarModel);
        return static_cast<CTask*>(task);
    }
    case 903:
        return MakeGoToPointAndStandStill(this);
    case 906:
        return MakeFollowNodeRoute(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask is dereferenced without a null check (quirk).
    switch (m_pSubTask->GetTaskType()) {
    case 701:
        return CreateSubTask(
            PedInVehicle(ped) && PedVehicle(ped) ? 710 : 906, ped);
    case 704:
        return CreateSubTask(903, ped);
    case 710:
        return CreateSubTask(704, ped);
    case 832:
        return CreateSubTask(PedInVehicle(ped) ? 710 : 906, ped);
    case 903:
    case 906:
        return CreateSubTask(1302, ped); // nullptr
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    int32 type;
    if (m_pTargetVehicle) {
        type = PedVehicle(ped) && PedInVehicle(ped) ? 710 : 701;
    } else if (PedVehicle(ped) && PedInVehicle(ped) &&
               ExtIsDriver(PedVehicle(ped), ped)) {
        type = 710;
    } else {
        type = 906;
    }
    return CreateSubTask(type, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() != 906)
        return subTask;

    CTaskTimer& timer = m_forceMakeCarTimer;
    if (m_iDesiredCarModel != -1 && !timer.m_bIsActive) {
        timer.m_bIsActive = 1;
        timer.m_iStartTime = timeInMilliseconds;
        timer.m_iDuration = 3000;
    } else if (!timer.m_bIsActive) {
        goto checkDistance; // desired model -1, timer inactive
    }
    // Inlined CTaskTimer::IsOutOfTime (TERAMATI): a stopped
    // timer resumes from now; the deadline compare is
    // unsigned, so a wrapped deadline counts as out of time.
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timeInMilliseconds;
        if (static_cast<uint32>(timer.m_iStartTime) +
                static_cast<uint32>(timer.m_iDuration) >
            static_cast<uint32>(timer.m_iStartTime))
            goto checkDistance;
    } else if (static_cast<uint32>(timer.m_iStartTime) +
                   static_cast<uint32>(timer.m_iDuration) >
               static_cast<uint32>(timeInMilliseconds)) {
        goto checkDistance;
    }
    // Out of time: force-create the desired car and restart
    // the timer (m_bIsStopped is already 0 on this path).
    subTask = CreateSubTask(832, ped);
    timer.m_bIsActive = 1;
    timer.m_iStartTime = timeInMilliseconds;
    timer.m_iDuration = 3000;
    return subTask;

checkDistance: {
    const CVector& pos = PedPos(ped);
    const float dx = pos.x - m_vTarget.x;
    const float dy = pos.y - m_vTarget.y;
    const float dz = pos.z - m_vTarget.z;
    // Original compares against the folded 2500.0f literal.
    if (dx * dx + dy * dy + dz * dz <=
        ms_fOnFootDistance * ms_fOnFootDistance)
        return subTask;
    const void* scanner =
        static_cast<const uint8*>(At<void*>(ped, 0x538)) + 0x180;
    void* vehicle = ExtGetClosestVehicleInRange(scanner);
    if (!vehicle || vehicle == m_pTargetVehicle ||
        !ExtIsVehicleStealable(vehicle, ped))
        return subTask;
    // Old reference is not cleaned up (quirk, TERAMATI); the
    // new one is registered after the subtask is created.
    m_pTargetVehicle = static_cast<CVehicle*>(vehicle);
    subTask = CreateSubTask(701, ped);
    ExtRegisterReference(
        vehicle, reinterpret_cast<void**>(&m_pTargetVehicle));
    return subTask;
}
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 918) {
        ExtClassSerializeError(918, GetTaskType());
        return;
    }
    SaveValue<CVector>(m_vTarget);
    SaveValue<int32>(m_iMoveState);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<int32>(ExtGetVehicleRef(m_pTargetVehicle));
    SaveValue<int32>(m_iDesiredCarModel);
}

CTask* Self::CreateTask() {
    const CVector target = LoadValue<CVector>();
    const int32 moveState = LoadValue<int32>();
    const float targetRadius = LoadValue<float>();
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* vehicle = vehicleRef == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    const int32 desiredCarModel = LoadValue<int32>();
    if (vehicle)
        return new Self(moveState, target, vehicle, targetRadius,
                        desiredCarModel);
    return new Self(moveState, target, targetRadius,
                    desiredCarModel);
}
