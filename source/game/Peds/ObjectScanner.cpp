#include "ObjectScanner.h"

#include <cstddef>

// CObjectScanner bodies; see ObjectScanner.h. CPed fields are
// reached by raw offset because Ped.h cannot be included here
// (stand-in conflicts, see header):
//   CPed +0x585 byte holding bInVehicle at bit 0 (CPedFlags
//   word at +0x584, bit 8; names/offsets from Ped.h),
//   +0x708 m_pMyVehicle (CVehicle*).

// CPed::IsAlive() const (0x59AFC8, already reversed in
// Ped.cpp). Declared returning uint8 so the original's
// bit-0-only test (tbz w0, #0, TERAMATI) is reproduced
// exactly; the real bool return only ever yields 0/1.
uint8 PedIsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");

namespace {

template <typename T>
T FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

} // namespace

// 0x5B6654. Field-load order is the original's (TERAMATI):
// m_pMyVehicle first, the flag byte only when a vehicle is
// present, IsAlive only when not skipped as in-vehicle.
void CObjectScanner::ScanForObjectsInRange(const CPed& ped) {
    if (FieldAt<const void*>(&ped, 0x708) &&
        (FieldAt<uint8>(&ped, 0x585) & 1))
        return;
    if ((PedIsAlive(&ped) & 1) == 0)
        return;
    // Qualified call: the original branches straight to the
    // base body (tail call), bypassing virtual dispatch.
    CEntityScanner::ScanForEntitiesInRange(OBJECT_SCAN, ped);
}

// 0x5B66A8.
CObject* CObjectScanner::GetClosestObjectInRange() const {
    return reinterpret_cast<CObject*>(m_pClosestEntity);
}

// CObjectScanner has no key function (no virtual override,
// implicit ctor/dtor), so its vtable is weak and only
// emitted where the class is instantiated -- and no TU
// instantiates it. This never-called anchor forces the
// weak vtable emission here, matching the original weak
// _ZTV14CObjectScanner (0x832F70, 24 bytes, single
// inherited ScanForEntitiesInRange slot).
namespace {
__attribute__((used)) CObjectScanner*
EmitObjectScannerVTable() {
    return new CObjectScanner;
}
} // namespace
