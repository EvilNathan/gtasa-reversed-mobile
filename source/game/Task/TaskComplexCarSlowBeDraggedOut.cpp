#include "TaskComplexCarSlowBeDraggedOut.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x18 matrix ptr (position at matrix+0x30, else ped
// +0x14), +0x585 byte (bit 0 = in vehicle, INFERENSI),
// +0x6C4 heading float, +0x708 vehicle ptr; vehicle +0x5A
// byte, +0x5A0 driver ptr. Virtual slots called raw on the
// subtask: GetTaskType 5 (0x28), MakeAbortable 7 (0x38).
// Inline subtask layouts (size / fields written; the rest
// stays uninitialised, quirk TERAMATI):
// - 816 CTaskSimpleCarSetPedOut 0x28: vehicle +0x10, door
//   +0x18, byte +0x1C = m_bDraggedBySelf ^ 1, +0x1D..0x21 = 0.
// - 821 CTaskSimpleCarSlowBeDraggedOut 0x38: byte +0x10 = 0,
//   ptr +0x18 = nullptr, vehicle +0x20, door +0x28, bool
//   +0x2C raw copy, byte +0x2D = 0, line-up utility +0x30.
// - 822 CTaskSimpleCarSetPedSlowDraggedOut 0x20: vehicle
//   +0x10, door +0x18.
// - 834 CTaskSimpleCarFallOut 0x38: like 821 without the two
//   bool bytes at +0x2C/+0x2D.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskSimpleDtor(void* self) asm("_ZN11CTaskSimpleD2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtMatrixSetRotate(void* matrix, float x, float y, float z)
    asm("_ZN7CMatrix9SetRotateEfff");
bool ExtSetPedSlowDraggedOutProcessPed(void* self, void* ped)
    asm("_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed");
void ExtLineUpCtor(void* self, const void* vec, int32 a, int32 b,
                   int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtLineUpDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");

// Weak vtable references for the inline-constructed subtasks,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexLeaveCar.cpp).
extern char vtSetPedOut[] asm("_ZTV23CTaskSimpleCarSetPedOut")
    __attribute__((weak));
extern char vtSlowBeDraggedOut[]
    asm("_ZTV30CTaskSimpleCarSlowBeDraggedOut")
    __attribute__((weak));
extern char vtSetPedSlowDraggedOut[]
    asm("_ZTV34CTaskSimpleCarSetPedSlowDraggedOut")
    __attribute__((weak));
extern char vtFallOut[] asm("_ZTV21CTaskSimpleCarFallOut")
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

using Self = CTaskComplexCarSlowBeDraggedOut;

// Shared inline-ctor tail: register the vehicle reference
// stored at task+off, only when non-null (TERAMATI).
void RegisterVehicle(void* task, std::size_t off, void* vehicle) {
    if (vehicle)
        ExtRegisterReference(
            vehicle, reinterpret_cast<void**>(
                         static_cast<uint8*>(task) + off));
}

CTask* MakeSetPedOut(const Self* self) { // type 816
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtSetPedOut);
    At<void*>(task, 0x10) = self->m_pTargetVehicle;
    At<int32>(task, 0x18) = self->m_iTargetDoor;
    At<uint8>(task, 0x1C) =
        static_cast<uint8>(At<uint8>(self, 0x24) ^ 1);
    At<uint32>(task, 0x1D) = 0;
    At<uint8>(task, 0x21) = 0;
    RegisterVehicle(task, 0x10, self->m_pTargetVehicle);
    return static_cast<CTask*>(task);
}

// Types 821 (slow) and 834 (fall out) share the layout; only
// 821 writes the bool bytes (TERAMATI).
CTask* MakeSlowOrFallOut(const Self* self, bool fallOut) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = 0;
    At<void*>(task, 0x18) = nullptr;
    SetVTable(task, fallOut ? vtFallOut : vtSlowBeDraggedOut);
    At<void*>(task, 0x20) = self->m_pTargetVehicle;
    At<int32>(task, 0x28) = self->m_iTargetDoor;
    if (!fallOut) {
        At<uint8>(task, 0x2C) = At<uint8>(self, 0x24);
        At<uint8>(task, 0x2D) = 0;
    }
    At<void*>(task, 0x30) = self->m_pTaskUtilityLineUpPedWithCar;
    RegisterVehicle(task, 0x20, self->m_pTargetVehicle);
    return static_cast<CTask*>(task);
}

CTask* MakeSetPedSlowDraggedOut(const Self* self) { // type 822
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtSetPedSlowDraggedOut);
    At<void*>(task, 0x10) = self->m_pTargetVehicle;
    At<int32>(task, 0x18) = self->m_iTargetDoor;
    RegisterVehicle(task, 0x10, self->m_pTargetVehicle);
    return static_cast<CTask*>(task);
}

// Inlined ComputeVehicleGetOutFlag (no symbol; TERAMATI from
// both call sites): 0x48 when the driver exists and is a
// player, else 0x20.
uint32 ComputeVehicleGetOutFlag(const Self* self) {
    void* driver = At<void*>(self->m_pTargetVehicle, 0x5A0);
    return (driver && ExtIsPlayer(driver)) ? 0x48 : 0x20;
}

bool PedInVehicle(const CPed* ped) {
    return (At<uint8>(ped, 0x585) & 1) &&
           At<void*>(ped, 0x708) != nullptr;
}

} // namespace

Self::CTaskComplexCarSlowBeDraggedOut(CVehicle* vehicle,
                                      int32 targetDoor,
                                      bool draggedBySelf)
    : m_pTargetVehicle(vehicle),
      m_iTargetDoor(targetDoor),
      m_bDraggedBySelf(draggedBySelf),
      m_pTaskUtilityLineUpPedWithCar(nullptr) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexCarSlowBeDraggedOut() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pTaskUtilityLineUpPedWithCar) {
        ExtLineUpDtor(m_pTaskUtilityLineUpPedWithCar);
        ::operator delete(m_pTaskUtilityLineUpPedWithCar);
    }
}

CTask* Self::Clone() const {
    Self* task =
        new Self(m_pTargetVehicle, m_iTargetDoor, m_bDraggedBySelf);
    // Raw byte copy in the original: bool bytes > 1 survive.
    At<uint8>(task, 0x24) = At<uint8>(this, 0x24);
    return task;
}

int32 Self::GetTaskType() const { return 823; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority != 2)
        return false;
    // Forward to the subtask (slot 7), result ignored; the
    // subtask is dereferenced without a null check (quirk).
    using AbortFn = bool (*)(void*, CPed*, int32, const CEvent*);
    void* const* vtable = At<void* const*>(m_pSubTask, 0);
    reinterpret_cast<AbortFn>(vtable[7])(m_pSubTask, ped, priority,
                                         event);
    // Stack CTaskSimpleCarSetPedSlowDraggedOut, inline ctor +
    // ProcessPed + inline dtor; result ignored (TERAMATI).
    alignas(8) char buf[0x20];
    ExtTaskSimpleCtor(buf);
    SetVTable(buf, vtSetPedSlowDraggedOut);
    At<void*>(buf, 0x10) = m_pTargetVehicle;
    At<int32>(buf, 0x18) = m_iTargetDoor;
    RegisterVehicle(buf, 0x10, m_pTargetVehicle);
    ExtSetPedSlowDraggedOutProcessPed(buf, ped);
    SetVTable(buf, vtSetPedSlowDraggedOut);
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(buf + 0x10));
    ExtTaskSimpleDtor(buf);
    return true;
}

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 816:
        return MakeSetPedOut(this);
    case 821:
        return MakeSlowOrFallOut(this, false);
    case 822:
        return MakeSetPedSlowDraggedOut(this);
    case 834:
        return MakeSlowOrFallOut(this, true);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!PedInVehicle(ped))
        return nullptr;
    // Subtask type via slot 5, no null check (quirk).
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(m_pSubTask, 0);
    switch (reinterpret_cast<TypeFn>(vtable[5])(m_pSubTask)) {
    case 834:
        return MakeSetPedOut(this);
    case 821:
        return MakeSetPedSlowDraggedOut(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!PedInVehicle(ped))
        return nullptr;
    // The original inlines the three helpers below in this
    // order (TERAMATI).
    PrepareVehicleForPedExit(ped);
    PreparePedForVehicleExit(ped);
    CreateTaskUtilityLineUpPedWithCar(ped);
    return CreateSubTask(m_bDraggedBySelf ? 834 : 821);
}

void Self::PrepareVehicleForPedExit(CPed*) {
    if (m_iTargetDoor != 10)
        return;
    uint8& byte = At<uint8>(m_pTargetVehicle, 0x5A);
    byte = static_cast<uint8>((byte & 0x7) |
                              ComputeVehicleGetOutFlag(this));
}

void Self::PreparePedForVehicleExit(CPed* ped) {
    const float heading = At<float>(ped, 0x6C4);
    void* matrix = At<void*>(ped, 0x18);
    if (matrix) {
        const float x = At<float>(matrix, 0x30);
        const float y = At<float>(matrix, 0x34);
        const float z = At<float>(matrix, 0x38);
        ExtMatrixSetRotate(matrix, 0.0f, 0.0f, heading);
        // Matrix ptr is reloaded and the saved position added
        // back onto whatever SetRotate left (TERAMATI).
        void* m = At<void*>(ped, 0x18);
        At<float>(m, 0x30) += x;
        At<float>(m, 0x34) += y;
        At<float>(m, 0x38) += z;
    } else {
        At<float>(ped, 0x14) = heading;
    }
    ExtSetPedState(ped, 0);
}

void Self::CreateTaskUtilityLineUpPedWithCar(CPed*) {
    void* utility = ::operator new(0x1C);
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    ExtLineUpCtor(utility, zero, 0, 0, m_iTargetDoor);
    m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(utility);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }
