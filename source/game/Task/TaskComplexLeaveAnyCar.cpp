#include "TaskComplexLeaveAnyCar.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x585 byte (bit 0 = in vehicle, INFERENSI), +0x708
// vehicle ptr. Inline subtask layout (CTaskComplexLeaveCar
// 0x50, fields written by the inlined LeaveCar ctor; the
// rest stays uninitialised, quirk TERAMATI): vehicle +0x18,
// door +0x20 = 0, delay +0x24, sensible/force halfword
// +0x28 copied raw from this+0x1C, die byte +0x2A = 0,
// line-up utility +0x30 = nullptr, door-flags/num-getting-in
// halfword +0x38 = 0, die anim +0x3C = 15, die-anim blend
// delta +0x40 = 4.0f, die-anim speed +0x44 = 1.0f, in-air
// byte +0x48 = 0. Bytes +0x2B, +0x3A..+0x3B and
// +0x49..+0x4F stay untouched. RegisterReference is called
// only when the vehicle is non-null (always true on this
// path, but the check is kept, TERAMATI).

namespace {

extern "C" {
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtLeaveCar[] asm("_ZTV20CTaskComplexLeaveCar")
    __attribute__((weak));
extern char vtSimpleNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexLeaveAnyCar;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
// The bool fields are saved straight from the object, no
// malloc copy (TERAMATI).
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

CTask* Self::Clone() const {
    Self* clone =
        new Self(m_iDelayTime, m_bSensibleLeaveCar, m_bForcePedOut);
    // The bool bytes travel as one halfword, so values > 1
    // survive the copy (quirk, TERAMATI).
    std::memcpy(&clone->m_bSensibleLeaveCar, &m_bSensibleLeaveCar,
                sizeof(uint16));
    return clone;
}

int32 Self::GetTaskType() const { return 714; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // A null ped is dereferenced (quirk, TERAMATI); the
    // in-vehicle byte is only read when a vehicle exists.
    if (!At<void*>(ped, 0x708) || !(At<uint8>(ped, 0x585) & 1)) {
        // CTaskSimpleNone, inline-constructed.
        void* task = CTask::operator new(0x10);
        ExtTaskSimpleCtor(task);
        SetVTable(task, vtSimpleNone);
        return static_cast<CTask*>(task);
    }
    // CTaskComplexLeaveCar, inline-constructed (see the
    // layout note at the top of this file). The vehicle,
    // delay and bool halfword are all reloaded after the
    // allocation (TERAMATI).
    void* task = CTask::operator new(0x50);
    void* vehicle = At<void*>(ped, 0x708);
    const int32 delay = m_iDelayTime;
    const uint16 bools = At<uint16>(this, 0x1C);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtLeaveCar);
    At<void*>(task, 0x18) = vehicle;
    At<int32>(task, 0x20) = 0;
    At<int32>(task, 0x24) = delay;
    At<uint16>(task, 0x28) = bools;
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

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    // GetTaskType is dispatched virtually (slot 5) every
    // time, so a subclass type is saved as-is and then
    // reported (quirk, TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 714) {
        ExtClassSerializeError(714, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iDelayTime);
    SaveByte(&m_bSensibleLeaveCar);
    SaveByte(&m_bForcePedOut);
}

CTask* Self::CreateTask() {
    const int32 delay = LoadValue<int32>();
    const uint8 sensible = LoadValue<uint8>();
    const uint8 force = LoadValue<uint8>();
    Self* task = new Self(delay, sensible != 0, force != 0);
    // The loaded bytes are stored raw, so values > 1
    // survive (quirk, TERAMATI).
    At<uint8>(task, 0x1C) = sensible;
    At<uint8>(task, 0x1D) = force;
    return task;
}
