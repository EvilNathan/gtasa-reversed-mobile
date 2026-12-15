// CEventVehicleOnFire reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44A338..0x44A51C and 0x44E36C..0x44E460. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed checks IsPlayer before IsAlive, so a dead
//    player ped is rejected by the player check first.
//  - The bInVehicle bit is tested three times in different
//    shapes: as bit 8 of the flags word at CPed+0x584 (ped in
//    a different vehicle -> unaffected), then twice as bit 0
//    of the byte at CPed+0x585 (grouped non-leader -> unaffected;
//    any other in-vehicle ped -> affected with no distance
//    check, even far away or with NaN positions).
//  - The distance test is full 3D (z counts), squared distance
//    <= 100.0f (rodata 0x738F6C), so NaN yields false.
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//
// CPed/CVehicle/CPedGroup stay opaque; fields are reached by
// offset and functions called through asm-labelled externals,
// like the other reversed classes. Field-name comments are
// INFERENSI unless they are members of CEventVehicleOnFire
// itself (m_pVehicleOnFire is DWARF, Events.h:2132).

#include "EventVehicleOnFire.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8
void* CPedGroups__GetPedsGroup(void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed"); // 0x5AE408
void* CPedGroupMembership__IsLeader(void*, void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed"); // 0x5AB91C

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

// CPlaceable position: matrix translation at m_pMat+0x30 when
// a matrix is allocated, else the simple transform at +0x08.
const float* entityPos(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return &field<float>(entity, 0x08);
    return &field<float>(matrix, 0x30);
}

} // namespace

// 0x44A338 — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
CEventVehicleOnFire::CEventVehicleOnFire(CVehicle* vehicleOnFire)
    : m_pVehicleOnFire(vehicleOnFire) {
    if (m_pVehicleOnFire)
        ext::CEntity__RegisterReference(m_pVehicleOnFire,
                                        &m_pVehicleOnFire);
}

// D1/D2 0x44A374; D0 0x44A39C additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventVehicleOnFire::~CEventVehicleOnFire() {
    if (m_pVehicleOnFire)
        ext::CEntity__CleanUpOldReference(m_pVehicleOnFire,
                                          &m_pVehicleOnFire);
}

// 0x44E36C
int32 CEventVehicleOnFire::GetEventType() const { return 79; }

// 0x44E374
int32 CEventVehicleOnFire::GetEventPriority() const { return 54; }

// 0x44E37C
int32 CEventVehicleOnFire::GetLifeTime() const { return 0; }

// 0x44E390 — plain re-construction, see quirk note above.
CEvent* CEventVehicleOnFire::CloneEditable() const {
    return new CEventVehicleOnFire(m_pVehicleOnFire);
}

// 0x44A424
bool CEventVehicleOnFire::AffectsPed(CPed* ped) const {
    if (!m_pVehicleOnFire)
        return false;
    // INFERENSI: ped +0x708 = m_pMyVehicle, flags +0x584 with
    // bit 8 = bInVehicle. In a different vehicle: unaffected.
    const void* pedVehicle = field<const void*>(ped, 0x708);
    if (pedVehicle && pedVehicle != m_pVehicleOnFire &&
        (field<uint64>(ped, 0x584) & 0x100))
        return false;
    if (truthy(ext::CPed__IsPlayer(ped)))
        return false;
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    void* group = ext::CPedGroups__GetPedsGroup(ped);
    if (group) {
        // INFERENSI: group +0x10 = membership. A grouped
        // non-leader in a vehicle is unaffected (quirk).
        const void* membership =
            static_cast<const char*>(group) + 0x10;
        if (!truthy(ext::CPedGroupMembership__IsLeader(
                const_cast<void*>(membership), ped)) &&
            (field<uint8>(ped, 0x585) & 1))
            return false;
    }
    // Same bInVehicle bit, byte shape: in-vehicle peds are
    // affected regardless of distance (quirk TERAMATI).
    if (field<uint8>(ped, 0x585) & 1)
        return true;
    const float* pedPos = entityPos(ped);
    const float* vehiclePos = entityPos(m_pVehicleOnFire);
    const float dx = pedPos[0] - vehiclePos[0];
    const float dy = pedPos[1] - vehiclePos[1];
    const float dz = pedPos[2] - vehiclePos[2];
    // <= (not !(>)) so NaN yields false, as the original
    // fcmp/b.le does (TERAMATI). Summation order as emitted.
    return dx * dx + dy * dy + dz * dz <= 100.0f;
}

// 0x44E384
float CEventVehicleOnFire::GetLocalSoundLevel() const {
    return 60.0f; // rodata 0x73B970
}
