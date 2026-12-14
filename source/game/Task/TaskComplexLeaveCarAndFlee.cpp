#include "TaskComplexLeaveCarAndFlee.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "TaskComplexLeaveCar.h"
#include "TaskComplexSmartFleePoint.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x538 intelligence ptr (task manager at +0x8 inside
// it, INFERENSI), +0x584 flag qword (bit 8), +0x708 vehicle
// ptr; vehicle +0x8 position fallback, +0x18 matrix ptr
// (position at matrix+0x30, basis vector at matrix+0x10),
// +0x32 int16 model index, +0x734 kind int. The model float
// comes from CModelInfo::ms_modelInfoPtrs[index] -> +0x30
// ptr -> float at +0x24 (names INFERENSI). Virtual slot
// called raw: subtask GetTaskType 5 (0x28), no null check.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// CTaskSimpleGoToPoint has no reversed header yet.
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float radius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern void* const modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
void* ExtGetWanderTaskByPedType(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
void ExtSetTask(void* manager, void* task, int32 slot, bool keep)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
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

using Self = CTaskComplexLeaveCarAndFlee;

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

int32 SubTaskType(const CTask* subTask) { // slot 5, no null check
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(subTask, 0);
    return reinterpret_cast<TypeFn>(vtable[5])(subTask);
}

// Type 704, built inline in the original: sensible is the
// raw wait byte and m_fDieAnimBlendDelta is 4.0, unlike the
// ctor defaults (quirks, TERAMATI); everything else matches
// CTaskComplexLeaveCar(vehicle, door, delay, wait, true).
CTask* MakeLeaveCar(const Self* self) {
    const uint8 wait = At<uint8>(self, 0x34);
    CTaskComplexLeaveCar* task = new CTaskComplexLeaveCar(
        self->m_pTargetVehicle, self->m_iTargetDoor,
        self->m_iDelayTime, wait != 0, true);
    At<uint8>(task, 0x28) = wait;
    task->m_fDieAnimBlendDelta = 4.0f;
    return task;
}

// Type 900: move state 6, flee point, target radius, both
// bools clear (TERAMATI).
CTask* MakeGoToPoint(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtGoToPointCtor(task, 6, self->m_vFleePoint,
                     goToTargetRadius, false, false);
    return static_cast<CTask*>(task);
}

// Type 910. With the wait flag set the point is the target
// vehicle's position, dereferenced with no null check
// (quirk, TERAMATI); scream clear.
CTask* MakeSmartFleePoint(const Self* self) {
    const CVector* point = &self->m_vFleePoint;
    if (At<uint8>(self, 0x34)) {
        void* vehicle = self->m_pTargetVehicle;
        void* matrix = At<void*>(vehicle, 0x18);
        point = reinterpret_cast<const CVector*>(
            matrix ? static_cast<uint8*>(matrix) + 0x30
                   : static_cast<uint8*>(vehicle) + 0x8);
    }
    return new CTaskComplexSmartFleePoint(
        *point, false,
        CTaskComplexSmartFleePoint::ms_fSafeDistance,
        CTaskComplexSmartFleePoint::ms_iFleeTime);
}

// Type 910 finished: wander task into manager slot 4.
CTask* InstallWanderTask(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    void* wander = ExtGetWanderTaskByPedType(ped);
    ExtSetTask(static_cast<uint8*>(intelligence) + 8, wander, 4,
               false);
    return nullptr;
}

} // namespace

Self::CTaskComplexLeaveCarAndFlee(CVehicle* vehicle,
                                  const CVector& fleePoint,
                                  int32 targetDoor,
                                  int32 delayTime,
                                  bool waitUntilCarHasSlowedDown)
    : m_pTargetVehicle(vehicle),
      m_iTargetDoor(targetDoor),
      m_vFleePoint(fleePoint),
      m_iDelayTime(delayTime),
      m_bWaitUntilCarHasSlowedDown(waitUntilCarHasSlowedDown) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexLeaveCarAndFlee() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Wait flag reset, not copied (quirk, TERAMATI).
    return new Self(m_pTargetVehicle, m_vFleePoint,
                    m_iTargetDoor, m_iDelayTime, false);
}

int32 Self::GetTaskType() const { return 706; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    switch (SubTaskType(m_pSubTask)) {
    case 704: {
        void* vehicle = At<void*>(ped, 0x708);
        if (!vehicle || At<int32>(vehicle, 0x734) != 5)
            return MakeSmartFleePoint(this);
        // Recompute the flee point behind/along the vehicle
        // basis: pos + basis * (-2 * model float), fused
        // multiply-add per component (TERAMATI). The matrix
        // is dereferenced for the basis even when null
        // (quirk, TERAMATI).
        const int16 modelIndex = At<int16>(vehicle, 0x32);
        const void* modelInfo = modelInfoPtrs[modelIndex];
        const void* colModel = At<void* const>(modelInfo, 0x30);
        const float scale = At<float>(colModel, 0x24) * -2.0f;
        void* matrix = At<void*>(vehicle, 0x18);
        const float* pos = reinterpret_cast<const float*>(
            matrix ? static_cast<uint8*>(matrix) + 0x30
                   : static_cast<uint8*>(vehicle) + 0x8);
        const float* basis = reinterpret_cast<const float*>(
            static_cast<uint8*>(matrix) + 0x10);
        m_vFleePoint.x = std::fmaf(basis[0], scale, pos[0]);
        m_vFleePoint.y = std::fmaf(basis[1], scale, pos[1]);
        m_vFleePoint.z = std::fmaf(basis[2], scale, pos[2]);
        return MakeGoToPoint(this);
    }
    case 900:
        return MakeSmartFleePoint(this);
    case 910:
        return InstallWanderTask(ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 704:
        return MakeLeaveCar(this);
    case 900:
        return MakeGoToPoint(this);
    case 910:
        return MakeSmartFleePoint(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Bit 8 of the ped flag qword at +0x584 (in-vehicle,
    // INFERENSI): leave the car first, else flee at once.
    return CreateSubTask((At<uint64>(ped, 0x584) & 0x100)
                             ? 704
                             : 910);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 706) {
        ExtClassSerializeError(706, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<CVector>(m_vFleePoint);
    SaveValue<int32>(m_iTargetDoor);
    SaveValue<int32>(m_iDelayTime);
    // Last byte saved straight from the member, no copy
    // (TERAMATI), so a poked value > 1 survives.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bWaitUntilCarHasSlowedDown, 1);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const CVector fleePoint = LoadValue<CVector>();
    const int32 targetDoor = LoadValue<int32>();
    const int32 delayTime = LoadValue<int32>();
    // Loaded as a raw byte; the ctor masks it to one bit.
    const uint8 wait = LoadValue<uint8>();
    return new Self(static_cast<CVehicle*>(vehicle), fleePoint,
                    targetDoor, delayTime, (wait & 1) != 0);
}
