#include "VehicleScanner.h"

#include <cstddef>

#include "../Core/Entity.h" // CEntity reference methods

// CVehicleScanner bodies; see VehicleScanner.h. CPed fields
// are reached by raw offset because Ped.h cannot be included
// here (stand-in conflicts, see EntityScanner.h):
//   +0x548 CharCreatedBy (uint8; == 2 is the mission-char
//   case, INFERENSI name), +0x585 ped flags byte (bit0 =
//   bInVehicle, INFERENSI name from the CPedFlags bit order),
//   +0x708 m_pMyVehicle. Names/offsets match Ped.h.

// Already-reversed external (original mangled name, TERAMATI
// via PLT/GOT relocation of the locked build).
bool ExtPedIsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

} // namespace

// 0x5B6564.
void CVehicleScanner::ScanForVehiclesInRange(const CPed& ped) {
    if (!ExtPedIsAlive(&ped))
        return;

    CEntity* vehicle = FieldAt<CEntity*>(&ped, 0x708);
    if (vehicle && (FieldAt<uint8>(&ped, 0x585) & 1)) {
        if (FieldAt<uint8>(&ped, 0x548) == 2)
            CEntityScanner::ScanForEntitiesInRange(VEHICLE_SCAN,
                                                   ped);
        if (m_pClosestEntity)
            m_pClosestEntity->CleanUpOldReference(
                &m_pClosestEntity);
        // The original re-reads m_pMyVehicle here, after the
        // calls above (TERAMATI), so a vehicle cleared during
        // the scan/cleanup lands in m_pClosestEntity as null
        // and is not registered.
        vehicle = FieldAt<CEntity*>(&ped, 0x708);
        m_pClosestEntity = vehicle;
        if (vehicle)
            vehicle->RegisterReference(&m_pClosestEntity);
        return;
    }

    CEntityScanner::ScanForEntitiesInRange(VEHICLE_SCAN, ped);
}

// 0x5B6600.
CVehicle* CVehicleScanner::GetClosestVehicleInRange() const {
    return reinterpret_cast<CVehicle*>(m_pClosestEntity);
}

// CVehicleScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it (it lives as an opaque block inside
// CPedIntelligence, vptr stamped from an asm external).
// This never-called anchor forces the weak vtable emission
// here, matching the original weak _ZTV15CVehicleScanner
// (0x8330B8, 24 bytes, single inherited
// ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CVehicleScanner*
EmitVehicleScannerVTable() {
    return new CVehicleScanner;
}
} // namespace
