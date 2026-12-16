// CEventCarUpsideDown reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44B16C..0x44B2EC and 0x44E9B4..0x44EA94. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The destructor calls CEntity::RegisterReference again
//    (identical PLT entry 0x225AA0 as the ctor and Clone),
//    never CleanUpOldReference, unlike sibling events such
//    as CEventGotKnockedOverByCar whose dtor tail-calls the
//    CleanUpOldReference PLT entry.
//  - AffectsPed never reads this or m_pVehicle; the ped's own
//    m_pMyVehicle decides. A null ped vehicle returns false
//    only when CharCreatedBy == 2; on any other CharCreatedBy
//    value the null vehicle is dereferenced unchecked.
//  - Vehicle type 5 is excluded only on the CharCreatedBy
//    == 2 path; types 2 and 9 are excluded on both paths.
//  - Clone goes through the plain constructor, so accumulated
//    time and persistence reset; a full event pool makes
//    CEvent::operator new return nullptr and the inlined ctor
//    then writes through it.
//  - IsPlayer/IsAlive results are tested by bit 0 only.
//
// CPed/CVehicle stay opaque; fields are reached by offset and
// functions called through asm-labelled externals, like the
// other reversed classes. Offsets: CPed +0x548 CharCreatedBy,
// +0x584 m_nPedFlags (bit 8 bInVehicle; word +0x590 bit 17
// bGetOutUpsideDownCar, read by the original as bit 49 of the
// 64-bit load at +0x58C), +0x708 m_pMyVehicle; CVehicle
// +0x734 m_baseVehicleType. Names from Peds/Ped.h and
// Vehicles/Vehicle.h, offsets TERAMATI.

#include "EventCarUpsideDown.h"

#include <cstdint>

namespace ext {

// Asm-labelled externals, original mangled names. All three
// are already reversed elsewhere in this repo
// (Core/Entity.cpp, Peds/Ped.cpp). Bool results are declared
// void* so the original bit-0 test (tbnz) is preserved, never
// normalised first.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}

} // namespace

// 0x44B16C — base fields as inlined there: accumulated time 0,
// not persistent (from the CEvent constructor).
CEventCarUpsideDown::CEventCarUpsideDown(CVehicle* vehicle)
    : m_pVehicle(vehicle) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
}

// D1/D2 0x44B1A0; D0 0x44B1C8 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator
// delete. RegisterReference again, not CleanUpOldReference
// (quirk TERAMATI, see header).
CEventCarUpsideDown::~CEventCarUpsideDown() {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
}

// 0x44E9B4
int32 CEventCarUpsideDown::GetEventType() const { return 45; }

// 0x44E9BC
int32 CEventCarUpsideDown::GetEventPriority() const { return 18; }

// 0x44E9C4
int32 CEventCarUpsideDown::GetLifeTime() const { return 0; }

// 0x44E9CC — plain re-construction, see quirk note above.
CEvent* CEventCarUpsideDown::Clone() const {
    return new CEventCarUpsideDown(m_pVehicle);
}

// 0x44B250
bool CEventCarUpsideDown::AffectsPed(CPed* ped) const {
    if (bit0(ext::CPed__IsPlayer(ped)))
        return false;
    // bInVehicle and bGetOutUpsideDownCar must both be set;
    // the original ORs the two inverted bits and rejects if
    // either is missing (TERAMATI).
    if (!(field<uint32>(ped, 0x584) & 0x100) ||
        !(field<uint32>(ped, 0x590) & (1u << 17)))
        return false;
    const void* pedVehicle = field<const void*>(ped, 0x708);
    if (field<uint8>(ped, 0x548) == 2) { // CharCreatedBy
        if (!pedVehicle)
            return false;
        const int32 vehicleType = field<int32>(pedVehicle, 0x734);
        if (vehicleType == 5 || vehicleType == 2 ||
            vehicleType == 9)
            return false;
    } else {
        // No null check on this path (quirk TERAMATI), and
        // type 5 is allowed here (quirk TERAMATI).
        const int32 vehicleType = field<int32>(pedVehicle, 0x734);
        if (vehicleType == 2 || vehicleType == 9)
            return false;
    }
    return bit0(ext::CPed__IsAlive(ped));
}
