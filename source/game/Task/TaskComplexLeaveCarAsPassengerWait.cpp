#include "TaskComplexLeaveCarAsPassengerWait.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// vehicle +0x18 matrix ptr, +0x5A8 passenger ptr array,
// +0x5EC passenger count byte; ped +0x8 position fallback,
// +0x18 matrix ptr (position at matrix+0x30). Virtual slots
// called raw: subtask GetTaskType 5 (0x28), MakeAbortable 7
// (0x38); the MakeAbortable bool result is tested as bit 0
// only (TERAMATI). Subtask pointers are dereferenced
// without null checks in CreateNextSubTask/ControlSubTask
// (quirk, TERAMATI).
// Inline subtask layouts (size / fields written; the rest
// stays uninitialised, quirk TERAMATI):
// - 704 CTaskComplexLeaveCar 0x50: vehicle +0x18, door and
//   delay ints +0x20/+0x24 = 0, halfword +0x28 = 1
//   (sensible set, force clear), byte +0x2A = 0, ptr +0x30
//   = nullptr, halfword +0x38 = 0, int +0x3C = 15, float
//   +0x40 = 4.0f, float +0x44 = 1.0f, byte +0x48 = 0;
//   bytes +0x2B..0x2F and +0x49..0x4F untouched.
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
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
bool ExtSetPedOutProcessPed(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void ExtSetPedOutDtor(void* self)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void ExtSetPedInCtor(void* self, void* vehicle, int32 door,
                     void* lineUp)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
bool ExtSetPedInProcessPed(void* self, void* ped)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed");
void ExtSetPedInDtor(void* self)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const float* target, float radius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from
// TaskComplexScreamInCarThenLeave.cpp).
extern char vtLeaveCar[] asm("_ZTV20CTaskComplexLeaveCar")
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

using Self = CTaskComplexLeaveCarAsPassengerWait;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

int32 SubTaskType(const CTask* subTask) { // slot 5, no null check
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(subTask, 0);
    return reinterpret_cast<TypeFn>(vtable[5])(subTask);
}

// Type 704's inline CTaskComplexLeaveCar(vehicle, 0, 0,
// true, false); note the die-anim blend delta is 4.0f here,
// not the 0.0f of the out-of-line ctor (TERAMATI).
CTask* MakeLeaveCar(const Self* self) {
    void* task = ExtTaskNew(0x50);
    void* vehicle = self->m_pTargetVehicle;
    ExtTaskComplexCtor(task);
    SetVTable(task, vtLeaveCar);
    At<void*>(task, 0x18) = vehicle;
    At<uint64>(task, 0x20) = 0;
    At<uint16>(task, 0x28) = 1;
    At<uint8>(task, 0x2A) = 0;
    At<void*>(task, 0x30) = nullptr;
    At<uint16>(task, 0x38) = 0;
    At<int32>(task, 0x3C) = 15;
    At<float>(task, 0x40) = 4.0f;
    At<float>(task, 0x44) = 1.0f;
    At<uint8>(task, 0x48) = 0;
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

// Type 900, CTaskSimpleGoToPoint(4, target, 1.5f, false,
// false) where target = ped position + vehicle right *
// (rand in [0,1) + 1) + vehicle up * sign * (rand in
// [0,1) + 1), sign = +1 when the second rand exceeds 0.5
// else -1 (TERAMATI; the 2^-31 scale constant is at
// 0x70C0E0). The vehicle matrix ptr is dereferenced
// without a null check (quirk, TERAMATI).
CTask* MakeGoToPoint(const Self* self, CPed* ped) {
    const float* basis =
        At<const float*>(self->m_pTargetVehicle, 0x18);
    const float rightX = basis[0], rightY = basis[1],
                rightZ = basis[2];
    const float upX = basis[4], upY = basis[5], upZ = basis[6];
    const float scale = 1.0f / 2147483648.0f;
    float side = static_cast<float>(std::rand()) * scale;
    const float sign =
        static_cast<float>(std::rand()) * scale > 0.5f ? 1.0f
                                                        : -1.0f;
    side = side * sign + sign;
    const float along =
        static_cast<float>(std::rand()) * scale + 1.0f;
    const void* matrix = At<const void*>(ped, 0x18);
    const float* pos = matrix
        ? reinterpret_cast<const float*>(
              static_cast<const uint8*>(matrix) + 0x30)
        : reinterpret_cast<const float*>(
              static_cast<const uint8*>(
                  static_cast<const void*>(ped)) +
              0x8);
    float target[3];
    target[0] = pos[0] + rightX * along + upX * side;
    target[1] = pos[1] + rightY * along + upY * side;
    target[2] = pos[2] + rightZ * along + upZ * side;
    void* task = ExtTaskNew(0x38);
    ExtGoToPointCtor(task, 4, target, 1.5f, false, false);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexLeaveCarAsPassengerWait(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexLeaveCarAsPassengerWait() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 730; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = SubTaskType(m_pSubTask);
    if (type == 900 || type == 709)
        return CreateSubTask(1302, ped);
    if (type == 704)
        return CreateSubTask(m_pTargetVehicle ? 900 : 1302, ped);
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 704:
        // The original inlines the
        // SetPedInZerothPassengerSeat body here (TERAMATI);
        // calling it is observably identical.
        SetPedInZerothPassengerSeat(ped);
        return MakeLeaveCar(this);
    case 709:
        return MakeSimpleCarDrive(this);
    case 900:
        return MakeGoToPoint(this, ped);
    default: // includes 1302 (finished)
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    return CreateSubTask(
        GetNextPassengerToLeave() == ped ? 704 : 709, ped);
}

CPed* Self::GetNextPassengerToLeave() const {
    const uint8 count = At<uint8>(m_pTargetVehicle, 0x5EC);
    for (uint32 i = 0; i < count; ++i) {
        void* passenger = At<void*>(
            m_pTargetVehicle, 0x5A8 + i * sizeof(void*));
        if (passenger)
            return static_cast<CPed*>(passenger);
    }
    return nullptr;
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    if (SubTaskType(subTask) != 709)
        return subTask;
    if (GetNextPassengerToLeave() != ped)
        return subTask;
    // MakeAbortable(ped, 1, nullptr), slot 7, bit 0 only.
    using AbortFn = uint8 (*)(void*, CPed*, int32, const void*);
    void* const* vtable = At<void* const*>(subTask, 0);
    if (!(reinterpret_cast<AbortFn>(vtable[7])(subTask, ped, 1,
                                               nullptr) &
          1))
        return subTask;
    return CreateSubTask(704, ped);
}

void Self::SetPedInZerothPassengerSeat(CPed* ped) const {
    alignas(8) char setPedOut[0x28];
    ExtSetPedOutCtor(setPedOut, m_pTargetVehicle, 8, true);
    At<uint8>(setPedOut, 0x1D) = 1;
    ExtSetPedOutProcessPed(setPedOut, ped);
    alignas(8) char setPedIn[0x40];
    ExtSetPedInCtor(setPedIn, m_pTargetVehicle, 8, nullptr);
    At<uint8>(setPedIn, 0x38) = 1;
    ExtSetPedInProcessPed(setPedIn, ped);
    ExtSetPedInDtor(setPedIn);
    ExtSetPedOutDtor(setPedOut);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 730) {
        ExtClassSerializeError(730, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
}
