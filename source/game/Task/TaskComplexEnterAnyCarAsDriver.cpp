#include "TaskComplexEnterAnyCarAsDriver.h"

#include <cfloat>
#include <cstdint>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x538 intelligence pointer (name INFERENSI), vehicle
// scanner at intelligence+0x180 with its 16-entry vehicle
// array at intelligence+0x190; entity +0x18 matrix pointer,
// position at matrix+0x30, or at entity+0x8 when the matrix
// is null. Bool results are tested as bit 0 only
// (TERAMATI), hence the uint8 return type below.
// Inline subtask layout (CTaskComplexEnterCarAsDriver
// 0x70, fields written by the inlined EnterCar base ctor;
// the rest stays uninitialised, quirk TERAMATI): vehicle
// +0x18, flag byte +0x20 keeps its top nibble and gets bit
// 0 set (asDriver; quit/carry bits clear), zeroes at
// +0x24..+0x33, move state 6 at +0x34, halfword +0x38 = 0,
// qword +0x48 = 0, byte +0x50 = 0, qword +0x58 = 0, byte
// +0x60 = 0, float +0x64 = -1; RegisterReference is called
// unconditionally (the vehicle is known non-null here) and
// the AsDriver vtable is written last. Bytes +0x21..+0x23,
// +0x3A..+0x47, +0x51..+0x57, +0x61..+0x63 and
// +0x68..+0x6F stay untouched.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void* ExtGetClosestVehicleInRange(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
uint8 ExtIsVehicleStealable(const void* vehicle, const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtEnterCar[] asm("_ZTV20CTaskComplexEnterCar")
    __attribute__((weak));
extern char vtEnterCarAsDriver[]
    asm("_ZTV28CTaskComplexEnterCarAsDriver")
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

// Entity position (TERAMATI): matrix+0x30, falling back to
// entity+0x8 when there is no matrix.
const float* EntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x8;
    return reinterpret_cast<const float*>(base);
}

using Self = CTaskComplexEnterAnyCarAsDriver;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

Self::CTaskComplexEnterAnyCarAsDriver() : CTaskComplex() {}

Self::~CTaskComplexEnterAnyCarAsDriver() {}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 717; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    void* vehicle = ExtGetClosestVehicleInRange(
        static_cast<uint8*>(intelligence) + 0x180);
    if (!vehicle || !(ExtIsVehicleStealable(vehicle, ped) & 1)) {
        // Fallback scan of the scanner array. The
        // intelligence pointer is reloaded from the ped
        // here (TERAMATI), so a stealable check that
        // swapped it would be honoured. A null ped or
        // intelligence is dereferenced (quirk, TERAMATI).
        intelligence = At<void*>(ped, 0x538);
        float bestDist = FLT_MAX;
        vehicle = nullptr;
        void** entries = reinterpret_cast<void**>(
            static_cast<uint8*>(intelligence) + 0x190);
        for (int i = 0; i < 16; ++i) {
            void* candidate = entries[i];
            if (!candidate)
                continue;
            const float* pedPos = EntityPos(ped);
            const float* vehPos = EntityPos(candidate);
            const float dx = pedPos[0] - vehPos[0];
            const float dy = pedPos[1] - vehPos[1];
            const float dz = pedPos[2] - vehPos[2];
            const float dist = dx * dx + dy * dy + dz * dz;
            // >= (not !(dist < best)): a NaN distance
            // still reaches the stealable check and can
            // win, poisoning bestDist (quirk, TERAMATI).
            if (dist >= bestDist)
                continue;
            if (ExtIsVehicleStealable(candidate, ped) & 1) {
                bestDist = dist;
                vehicle = candidate;
            }
        }
    }
    if (!vehicle) {
        // CTaskSimpleNone, inline-constructed.
        void* task = ExtTaskNew(0x10);
        ExtTaskSimpleCtor(task);
        SetVTable(task, vtSimpleNone);
        return static_cast<CTask*>(task);
    }
    // CTaskComplexEnterCarAsDriver, inline-constructed
    // (see the layout note at the top of this file).
    void* task = ExtTaskNew(0x70);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtEnterCar);
    At<void*>(task, 0x18) = vehicle;
    At<int32>(task, 0x34) = 6;
    At<uint64>(task, 0x2C) = 0;
    At<uint64>(task, 0x24) = 0;
    At<uint8>(task, 0x20) =
        static_cast<uint8>((At<uint8>(task, 0x20) & 0xF0) | 1);
    At<uint16>(task, 0x38) = 0;
    At<void*>(task, 0x48) = nullptr;
    At<uint8>(task, 0x50) = 0;
    At<void*>(task, 0x58) = nullptr;
    At<uint8>(task, 0x60) = 0;
    At<float>(task, 0x64) = -1.0f;
    ExtRegisterReference(vehicle, &At<void*>(task, 0x18));
    SetVTable(task, vtEnterCarAsDriver);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 717)
        ExtClassSerializeError(717, GetTaskType());
}
