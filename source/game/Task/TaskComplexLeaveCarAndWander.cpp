#include "TaskComplexLeaveCarAndWander.h"

#include <cstdlib>

#include "TaskComplexLeaveCar.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x538 intelligence ptr (task manager at +0x8 inside
// it, slot 4 task at +0x28, INFERENSI). Virtual slot called
// raw: subtask/slot-4 GetTaskType 5 (0x28), no null check on
// m_pSubTask.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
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
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing it.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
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

using Self = CTaskComplexLeaveCarAndWander;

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

int32 TaskTypeOf(const CTask* task) { // slot 5, no null check
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(task, 0);
    return reinterpret_cast<TypeFn>(vtable[5])(task);
}

// Type 704, built inline in the original: sensible is the
// raw byte, force-get-out clear and m_fDieAnimBlendDelta
// 4.0, unlike the ctor defaults (quirks, TERAMATI);
// everything else matches CTaskComplexLeaveCar(vehicle,
// door, delay, sensible, false).
CTask* MakeLeaveCar(const Self* self) {
    const uint8 sensible = At<uint8>(self, 0x28);
    CTaskComplexLeaveCar* task = new CTaskComplexLeaveCar(
        self->m_pTargetVehicle, self->m_iTargetDoor,
        self->m_iDelayTime, sensible != 0, false);
    At<uint8>(task, 0x28) = sensible;
    task->m_fDieAnimBlendDelta = 4.0f;
    return task;
}

// Type 200: CTaskSimpleNone, inline (TERAMATI).
CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtNone + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexLeaveCarAndWander(CVehicle* vehicle,
                                    int32 targetDoor,
                                    int32 delayTime,
                                    bool sensibleLeaveCar)
    : m_pTargetVehicle(vehicle),
      m_iTargetDoor(targetDoor),
      m_iDelayTime(delayTime),
      m_bSensibleLeaveCar(sensibleLeaveCar) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexLeaveCarAndWander() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetVehicle, m_iTargetDoor,
                           m_iDelayTime, m_bSensibleLeaveCar);
    // Sensible byte copied raw, not masked (quirk, TERAMATI).
    At<uint8>(clone, 0x28) = At<uint8>(this, 0x28);
    return clone;
}

int32 Self::GetTaskType() const { return 707; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = TaskTypeOf(m_pSubTask);
    if (type == 704 || type == 200) {
        void* intelligence = At<void*>(ped, 0x538);
        void* slot4 = At<void*>(intelligence, 0x28);
        if (!slot4 ||
            TaskTypeOf(static_cast<const CTask*>(slot4)) != 912) {
            // Intelligence reloaded after the slot-4 check
            // when slot 4 was occupied (TERAMATI); the null
            // path reuses the first load, same value either
            // way unless GetTaskType mutated the ped.
            if (slot4)
                intelligence = At<void*>(ped, 0x538);
            void* wander = ExtGetWanderTaskByPedType(ped);
            ExtSetTask(static_cast<uint8*>(intelligence) + 8,
                       wander, 4, false);
        }
    }
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 200:
        return MakeNone();
    case 704:
        return MakeLeaveCar(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Bit 8 of the ped flag qword at +0x584 (in-vehicle,
    // INFERENSI): leave the car first, else none.
    return CreateSubTask((At<uint64>(ped, 0x584) & 0x100)
                             ? 704
                             : 200);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 707) {
        ExtClassSerializeError(707, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetDoor);
    SaveValue<int32>(m_iDelayTime);
    // Last byte saved straight from the member, no copy
    // (TERAMATI), so a poked value > 1 survives.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bSensibleLeaveCar, 1);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    // Door/delay loaded swapped relative to Serialize
    // (quirk, TERAMATI): first int read becomes the delay.
    const int32 delayTime = LoadValue<int32>();
    const int32 targetDoor = LoadValue<int32>();
    // Loaded as a raw byte; the ctor masks it to one bit.
    const uint8 sensible = LoadValue<uint8>();
    return new Self(static_cast<CVehicle*>(vehicle), targetDoor,
                    delayTime, (sensible & 1) != 0);
}
