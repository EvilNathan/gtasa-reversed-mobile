#include "TaskComplexScreamInCarThenLeave.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x538 intelligence ptr (task manager at +0x8 inside
// it, INFERENSI); vehicle +0x8 position fallback, +0x18
// matrix ptr (position at matrix+0x30), +0x5A0 driver ptr.
// Virtual slots called raw: subtask GetTaskType 5 (0x28),
// MakeAbortable 7 (0x38); vehicle CanPedStepOutCar 58
// (0x1D0) and CanPedJumpOutCar 59 (0x1D8), names TERAMATI
// from the CVehicle vtable relocations. Bool results are
// tested as a low byte/bit only (TERAMATI), hence the uint8
// return types below.
// Inline subtask layouts (size / fields written; the rest
// stays uninitialised, quirk TERAMATI):
// - 706 CTaskComplexLeaveCarAndFlee 0x38: vehicle +0x18,
//   int +0x20 = 0, vehicle position +0x24, int +0x30 = 0,
//   bool +0x34 = flag; bytes +0x35..0x37 untouched.
// - 709 CTaskSimpleCarDrive 0x78: vehicle +0x10, zeroes at
//   +0x18/+0x20/+0x28, halfword +0x30 = 0, int +0x34 = -1,
//   qword +0x50 = 0, int +0x58 = 0, zeroes +0x60..0x6D,
//   flag byte +0x70 keeps bits 6-7, sets bit 3, clears the
//   rest; +0x38..0x4F, +0x5C..0x5F, +0x6E..0x77 untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
uint8 ExtIsPlayerOnAMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
void* ExtGetWanderTaskByPedType(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
void ExtSetTask(void* manager, void* task, int32 slot, bool keep)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
int16 ExtSay(void* ped, uint16 sound, uint32 a, float volume,
             uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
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
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// Weak vtable references for the inline-constructed subtasks,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexCarSlowBeDraggedOut.cpp).
extern char vtLeaveCarAndFlee[]
    asm("_ZTV27CTaskComplexLeaveCarAndFlee")
    __attribute__((weak));
extern char vtSimpleCarDrive[] asm("_ZTV19CTaskSimpleCarDrive")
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexScreamInCarThenLeave;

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

// Type 706. The vehicle is dereferenced for its position
// without a null check (quirk, TERAMATI); the reference is
// registered only when non-null, which a null vehicle never
// reaches.
CTask* MakeLeaveCarAndFlee(const Self* self, uint8 flag) {
    void* task = ExtTaskNew(0x38);
    void* vehicle = self->m_pTargetVehicle;
    void* matrix = At<void*>(vehicle, 0x18);
    const uint8* pos = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(vehicle) + 0x8;
    ExtTaskComplexCtor(task);
    SetVTable(task, vtLeaveCarAndFlee);
    At<void*>(task, 0x18) = vehicle;
    At<int32>(task, 0x20) = 0;
    std::memcpy(static_cast<uint8*>(task) + 0x24, pos, 12);
    At<int32>(task, 0x30) = 0;
    At<uint8>(task, 0x34) = flag;
    if (vehicle)
        ExtRegisterReference(vehicle, &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

// Type 709, inline CTaskSimpleCarDrive ctor with a null
// utility and drive-any-car clear (INFERENSI from the flag
// byte; the writes themselves are TERAMATI).
CTask* MakeSimpleCarDrive(const Self* self) {
    void* task = ExtTaskNew(0x78);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtSimpleCarDrive);
    void* vehicle = self->m_pTargetVehicle;
    At<void*>(task, 0x10) = vehicle;
    uint8 flags = At<uint8>(task, 0x70);
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0x28) = nullptr;
    At<uint16>(task, 0x30) = 0;
    At<void*>(task, 0x18) = nullptr;
    flags = static_cast<uint8>((flags & 0xC3) | 0x8);
    std::memset(static_cast<uint8*>(task) + 0x60, 0, 0xE);
    At<uint8>(task, 0x70) = flags;
    if (vehicle) {
        ExtRegisterReference(vehicle, &At<void*>(task, 0x10));
        flags = At<uint8>(task, 0x70); // reloaded, TERAMATI
    }
    At<uint8>(task, 0x70) = static_cast<uint8>(flags & 0xFC);
    At<int32>(task, 0x58) = 0;
    At<int32>(task, 0x34) = -1;
    At<uint64>(task, 0x50) = 0;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexScreamInCarThenLeave(CVehicle* vehicle,
                                       int32 targetDoor)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(targetDoor) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexScreamInCarThenLeave() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor);
}

int32 Self::GetTaskType() const { return 708; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority != 2)
        return false;
    // Forward to the subtask (slot 7), no null check (quirk).
    using AbortFn = bool (*)(void*, CPed*, int32, const CEvent*);
    void* const* vtable = At<void* const*>(m_pSubTask, 0);
    return reinterpret_cast<AbortFn>(vtable[7])(m_pSubTask, ped,
                                                priority, event);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    switch (SubTaskType(m_pSubTask)) {
    case 706:
        return CreateSubTask(1302, ped);
    case 709:
        return CreateSubTask(706, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 706:
        if (ExtIsPlayerOnAMission() & 0xFF)
            return MakeLeaveCarAndFlee(this, 0);
        return MakeLeaveCarAndFlee(
            this,
            static_cast<uint8>((std::rand() & 0x3FF) < 0x201));
    case 709:
        // Timer start; m_bIsStopped is not cleared (quirk).
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(timerNow);
        m_timer.m_iDuration = 5000;
        return MakeSimpleCarDrive(this);
    case 1302: {
        void* intelligence = At<void*>(ped, 0x538);
        void* wander = ExtGetWanderTaskByPedType(ped);
        ExtSetTask(static_cast<uint8*>(intelligence) + 8, wander,
                   4, false);
        return nullptr;
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    return CreateSubTask(
        (ExtIsPlayerOnAMission() & 0xFF) ? 706 : 709, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_timer.m_bIsActive) {
        uint32 start, now;
        if (m_timer.m_bIsStopped) {
            // Restart the timer from now (TERAMATI).
            m_timer.m_bIsStopped = 0;
            now = timerNow;
            start = now;
            m_timer.m_iStartTime = static_cast<int32>(now);
        } else {
            start = static_cast<uint32>(m_timer.m_iStartTime);
            now = timerNow;
        }
        // Unsigned expiry comparison (quirk, TERAMATI).
        if (start + static_cast<uint32>(m_timer.m_iDuration) <=
                now &&
            SubTaskType(m_pSubTask) == 709 && m_pTargetVehicle) {
            void* vehicle = m_pTargetVehicle;
            if (At<void*>(vehicle, 0x5A0)) {
                using StepFn = uint8 (*)(const void*, bool);
                using JumpFn = uint8 (*)(const void*, CPed*);
                void* const* vtable = At<void* const*>(vehicle, 0);
                if (!(reinterpret_cast<StepFn>(vtable[58])(
                          vehicle, false) &
                      1)) {
                    if (!(reinterpret_cast<JumpFn>(vtable[59])(
                              vehicle, ped) &
                          1)) {
                        CTask* subTask = m_pSubTask;
                        ExtSay(ped, 347, 0, 1.0f, 0, 0, 0);
                        return subTask;
                    }
                }
            }
            return CreateSubTask(706, ped);
        }
    }
    const int32 type = SubTaskType(m_pSubTask);
    CTask* subTask = m_pSubTask;
    if (type == 709)
        ExtSay(ped, 227, 0, 1.0f, 0, 0, 0);
    return subTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 708) {
        ExtClassSerializeError(708, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetDoor);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 targetDoor = LoadValue<int32>();
    return new Self(static_cast<CVehicle*>(vehicle), targetDoor);
}
