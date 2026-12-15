#include "TaskComplexUseWaterCannon.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw field
// map: CPed +0x708 vehicle*; CVehicle +0x5A m_info byte
// (status in bits 3..7, tested (b & 0xF8) == 0x18);
// CFire +0x00 flags byte (bit 0 = active, cross-checked
// against Core/FireManager.h).
//
// Quirks kept: CreateNextSubTask dereferences
// m_pSubTask without a null check, calls its
// GetTaskType, discards the result and returns nullptr;
// neither ControlSubTask nor ExtinguishFire null-checks
// the ped's vehicle, and m_pFire is dereferenced (no
// null check) whenever the vehicle status matches; the
// inline CTaskSimpleCarDriveTimed zeroes only bytes
// 0x74..0x81 (two overlapping qword stores at +0x7A
// then +0x74), leaving 0x82..0x87 as allocation
// garbage; Clone copies m_pFire. Clone/GetTaskType
// were header-inline in the original (weak symbols,
// TERAMATI via nm) and stay weak here, defined
// out-of-line.

namespace {

extern "C" {
void* CannonTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void CannonCarDriveCtorC1(void* self, void* vehicle,
                          void* utility, bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void CannonCarDriveCtorC2(void* self, void* vehicle,
                          void* utility, bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void CannonFireTruckControl(void* vehicle, void* fire)
    asm("_ZN11CAutomobile16FireTruckControlEP5CFire");
// Weak vtable reference for the inline-constructed
// timed task, so host tests link with this null
// instead of stubbing the vtable (sibling pattern).
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed")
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

void* PedVehicle(const CPed* ped) {
    return At<void*>(ped, 0x708);
}

// Vehicle status 3 (name BELUM TERBUKTI) and fire
// active. Evaluation order and missing null checks
// match the original (TERAMATI).
bool CannonReady(void* vehicle, const CFire* fire) {
    if ((At<uint8>(vehicle, 0x5A) & 0xF8) != 0x18)
        return false;
    return (At<uint8>(fire, 0x00) & 0x01) != 0;
}

} // namespace

using Self = CTaskComplexUseWaterCannon;

Self::CTaskComplexUseWaterCannon(CFire* fire) : m_pFire(fire) {}

Self::~CTaskComplexUseWaterCannon() = default;

__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pFire);
}

__attribute__((weak)) int32 Self::GetTaskType() const {
    return 109;
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // Result discarded, no null check (quirk, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* task = CannonTaskNew(0x78);
    CannonCarDriveCtorC1(task, PedVehicle(ped), nullptr, false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_pSubTask->GetTaskType() != 709)
        return m_pSubTask;
    void* vehicle = PedVehicle(ped);
    if (CannonReady(vehicle, m_pFire)) {
        CannonFireTruckControl(vehicle, m_pFire);
        return m_pSubTask;
    }
    // Inline CTaskSimpleCarDriveTimed(vehicle), size
    // 0x88: base C2 ctor, then the two overlapping
    // zero qwords and the timed vtable (TERAMATI).
    // Timed member names BELUM TERBUKTI.
    void* task = CannonTaskNew(0x88);
    CannonCarDriveCtorC2(task, vehicle, nullptr, false);
    At<uint64>(task, 0x7A) = 0;
    At<uint64>(task, 0x74) = 0;
    At<void*>(task, 0) =
        vtCarDriveTimed
            ? static_cast<void*>(vtCarDriveTimed + 0x10)
            : nullptr;
    return static_cast<CTask*>(task);
}

bool Self::ExtinguishFire(CPed* ped) {
    void* vehicle = PedVehicle(ped);
    if (!CannonReady(vehicle, m_pFire))
        return true;
    CannonFireTruckControl(vehicle, m_pFire);
    return false;
}
