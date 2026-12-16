#include "TaskSimpleSetPedAsAutoDriver.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CVehicle: +0x5A status byte (low 3 bits kept, bits 3-4
//   set, bits 5-7 cleared), +0x4EA byte := 1 (INFERENSI
//   AutoPilot mission), +0x500 byte := 10 (INFERENSI cruise
//   speed), +0x568 flags qword (bit 4 := NOT bit 41; flag
//   names BELUM TERBUKTI). No null check anywhere the
//   original has none — quirks kept.
// Externals (TERAMATI via PLT/GOT relocations): CTaskSimple
// ctor/dtor and CTask operator new/delete come through the
// base class; the rest are reached by asm label.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtJoinCarWithRoadSystem(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleSetPedAsAutoDriver;

} // namespace

Self::CTaskSimpleSetPedAsAutoDriver(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleSetPedAsAutoDriver() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // The original inlines the ctor (TERAMATI), so the clone
    // registers its own reference on the same vehicle.
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 827; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return false;
}

bool Self::ProcessPed(CPed* /*ped*/) {
    // The ped is never read and the vehicle never null-checked
    // (quirks, TERAMATI). The vehicle pointer is reloaded
    // before every write, as in the original.
    ExtJoinCarWithRoadSystem(m_pTargetVehicle);
    At<uint8>(m_pTargetVehicle, 0x5A) =
        uint8((At<uint8>(m_pTargetVehicle, 0x5A) & 7) | 0x18);
    At<uint8>(m_pTargetVehicle, 0x4EA) = 1;
    At<uint8>(m_pTargetVehicle, 0x500) = 10;
    const uint64 flags = At<uint64>(m_pTargetVehicle, 0x568);
    At<uint64>(m_pTargetVehicle, 0x568) =
        (flags & (uint64(1) << 41)) ? (flags & ~uint64(0x10))
                                    : (flags | uint64(0x10));
    return true;
}
