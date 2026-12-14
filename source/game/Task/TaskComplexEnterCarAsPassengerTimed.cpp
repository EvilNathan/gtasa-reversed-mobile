#include "TaskComplexEnterCarAsPassengerTimed.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x585 flag byte (bit 0 = in vehicle, INFERENSI from
// the other task classes); vehicle +0x5A8 passengers,
// +0x5E8 m_nNumPassengers, +0x5EC m_nMaxPassengers (names
// cross-checked against Vehicles/Vehicle.h). Virtual slot
// called raw: subtask MakeAbortable 7 (0x38). Bool results
// are tested as bit 0 only (TERAMATI), hence the uint8
// return types below.
// Inline subtask layout (CTaskComplexEnterCarAsPassenger
// 0x70, fields written by the inlined EnterCar base ctor;
// the rest stays uninitialised, quirk TERAMATI): vehicle
// +0x18, flag byte +0x20 keeps its top nibble and gets the
// carry flag at bit 3 (asDriver/quit bits clear), zeroes at
// +0x24..+0x33 (door/door-opposite/seat/dragged time),
// halfword +0x38 = 0, qword +0x48 = 0, byte +0x50 = 0,
// qword +0x58 = 0, byte +0x60 = 0, float +0x64 = -1; then
// the AsPassenger vtable, seat at +0x2C and move state at
// +0x34 are written over it. Bytes +0x21..+0x23,
// +0x3A..+0x47, +0x51..+0x57, +0x61..+0x63 and
// +0x68..+0x6F stay untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
uint8 ExtIsTemporaryEvent(const void* event)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
int32 ExtComputePassengerIndexFromCarDoor(const void* vehicle,
                                          int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
void ExtSetPedInAsPassengerCtor(void* self, void* vehicle,
                                int32 seat, void* utility)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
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

// Weak vtable references for the inline-constructed subtask,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexScreamInCarThenLeave.cpp).
extern char vtEnterCar[] asm("_ZTV20CTaskComplexEnterCar")
    __attribute__((weak));
extern char vtEnterCarAsPassenger[]
    asm("_ZTV31CTaskComplexEnterCarAsPassenger")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexEnterCarAsPassengerTimed;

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

// Subtask MakeAbortable (slot 7), no null check (quirk).
uint8 SubTaskMakeAbortable(CTask* subTask, CPed* ped,
                           int32 priority, const CEvent* event) {
    using AbortFn = uint8 (*)(void*, CPed*, int32, const CEvent*);
    void* const* vtable = At<void* const*>(subTask, 0);
    return reinterpret_cast<AbortFn>(vtable[7])(subTask, ped,
                                                priority, event);
}

// CTaskTimer::Stop inlined (TERAMATI): the stopped flag is
// set and the remaining duration kept, without checking
// whether the timer was already stopped (quirk). The caller
// checks m_bIsActive first.
void StopTimerNow(Self* self) {
    self->m_timer.m_bIsStopped = 1;
    self->m_timer.m_iDuration = self->m_timer.m_iDuration +
                                self->m_timer.m_iStartTime -
                                static_cast<int32>(timerNow);
}

} // namespace

const int32 Self::ms_iTime = 20000;

Self::CTaskComplexEnterCarAsPassengerTimed(
    CVehicle* vehicle, int32 targetSeat, int32 time,
    bool carryOnAfterFallingOff)
    : m_pTargetVehicle(vehicle), m_iTime(time),
      m_iTargetSeat(targetSeat),
      m_bCarryOnAfterFallingOff(carryOnAfterFallingOff),
      m_iMoveState(6) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexEnterCarAsPassengerTimed() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    const uint8 result =
        SubTaskMakeAbortable(m_pSubTask, ped, priority, event);
    if ((priority == 1 || priority == 2) && (result & 1) &&
        !(event && (ExtIsTemporaryEvent(event) & 1)) &&
        m_timer.m_bIsActive)
        StopTimerNow(this);
    return result & 1;
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pTargetVehicle, m_iTargetSeat,
                           m_iTime, m_bCarryOnAfterFallingOff);
    clone->m_iMoveState = m_iMoveState;
    return clone;
}

int32 Self::GetTaskType() const { return 712; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    if (!m_pTargetVehicle)
        return nullptr;
    if (m_iTime >= 0) {
        // Timer start; m_bIsStopped is not cleared (quirk).
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(timerNow);
        m_timer.m_iDuration = m_iTime;
    }
    // Inline CTaskComplexEnterCarAsPassenger construction.
    void* task = ExtTaskNew(0x70);
    void* vehicle = m_pTargetVehicle;
    const int32 targetSeat = m_iTargetSeat;
    const uint8 carry = m_bCarryOnAfterFallingOff ? 1 : 0;
    ExtTaskComplexCtor(task);
    SetVTable(task, vtEnterCar);
    At<void*>(task, 0x18) = vehicle;
    At<uint8>(task, 0x20) = static_cast<uint8>(
        (At<uint8>(task, 0x20) & 0xF0) | (carry << 3));
    At<uint64>(task, 0x24) = 0;
    At<uint64>(task, 0x2C) = 0;
    At<int32>(task, 0x34) = 6;
    At<uint16>(task, 0x38) = 0;
    At<void*>(task, 0x48) = nullptr;
    At<uint8>(task, 0x50) = 0;
    At<void*>(task, 0x58) = nullptr;
    At<uint8>(task, 0x60) = 0;
    At<float>(task, 0x64) = -1.0f;
    if (vehicle)
        ExtRegisterReference(vehicle, &At<void*>(task, 0x18));
    SetVTable(task, vtEnterCarAsPassenger);
    At<int32>(task, 0x2C) = targetSeat;
    At<int32>(task, 0x34) = m_iMoveState;
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    if (!m_timer.m_bIsActive)
        return m_pSubTask;
    uint32 start;
    if (m_timer.m_bIsStopped) {
        // Restart the timer from now (TERAMATI).
        m_timer.m_bIsStopped = 0;
        start = timerNow;
        m_timer.m_iStartTime = static_cast<int32>(start);
    } else {
        start = static_cast<uint32>(m_timer.m_iStartTime);
    }
    // Unsigned expiry comparison (quirk, TERAMATI).
    if (start + static_cast<uint32>(m_timer.m_iDuration) >
        timerNow)
        return m_pSubTask;
    if (!(SubTaskMakeAbortable(m_pSubTask, ped, 1, nullptr) & 1))
        return m_pSubTask;
    if (At<uint8>(ped, 0x585) & 1)
        return m_pSubTask;
    void* vehicle = m_pTargetVehicle;
    // A free seat (seat 0 with room for another passenger)
    // skips the occupancy check (TERAMATI). Otherwise the
    // target seat is passed to ComputePassengerIndexFromCarDoor
    // as its door argument (TERAMATI; whether the original
    // source meant a door here is BELUM TERBUKTI).
    const bool seatFree =
        m_iTargetSeat == 0 &&
        At<uint8>(vehicle, 0x5E8) < At<uint8>(vehicle, 0x5EC);
    if (!seatFree) {
        const int32 index = ExtComputePassengerIndexFromCarDoor(
            vehicle, m_iTargetSeat);
        if (At<void*>(vehicle,
                      0x5A8 + static_cast<std::size_t>(index) * 8))
            return m_pSubTask;
    }
    void* task = ExtTaskNew(0x40);
    ExtSetPedInAsPassengerCtor(task, vehicle, m_iTargetSeat,
                               nullptr);
    At<uint8>(task, 0x38) = 1;
    return static_cast<CTask*>(task);
}

void Self::StopTimer(const CEvent* event) {
    if (ExtIsTemporaryEvent(event) & 1)
        return;
    if (m_timer.m_bIsActive)
        StopTimerNow(this);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 712) {
        ExtClassSerializeError(712, GetTaskType());
        return;
    }
    // No null check on the vehicle (quirk, TERAMATI).
    SaveValue<int32>(ExtGetVehicleRef(m_pTargetVehicle));
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    return new Self(static_cast<CVehicle*>(vehicle), 0, ms_iTime,
                    false);
}
