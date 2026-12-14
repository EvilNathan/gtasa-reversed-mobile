#include "EventDraggedOutCar.h"

// CEventDraggedOutCar reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x443980..0x443B58
// and 0x44CC98..0x44CDBC. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Ctor/dtor register and clean up the vehicle reference
//    before the dragging-ped reference, opposite the member
//    declaration order; each member is re-read after the first
//    call, so a callee that rewrites the other member (through
//    the registered reference) is honoured.
//  - AffectsPed never compares its argument to m_pDraggingPed
//    or m_pVehicle: alive argument + non-null dragging ped is
//    enough, and a dead argument short-circuits before
//    m_pDraggingPed is even read.
//  - AffectsPedGroup ignores `this` entirely: any group led by
//    the player ped is affected by every such event.
//  - GetSourceEntity returns the dragging ped, not the vehicle.
//  - CloneEditable goes through the plain ctor (editable fields
//    reset, accumulated time 0); a full event pool makes
//    CEvent::operator new return nullptr and the inlined ctor
//    then writes through it (same pattern as CEventGunShot).

namespace ext {

// Asm-labelled externals, original mangled names. CPed /
// CVehicle / CPedGroup stay opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv");
// this = CPedGroupMembership at group+0x10 (DWARF offset).
CPed* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
CPed* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");

} // namespace ext

CEventDraggedOutCar::CEventDraggedOutCar(const CVehicle* pVehicle,
                                         const CPed* pDraggingPed,
                                         const bool bIsDriver)
    : m_pDraggingPed(const_cast<CPed*>(pDraggingPed)),
      m_pVehicle(const_cast<CVehicle*>(pVehicle)),
      m_bWasDriver(bIsDriver) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
    if (m_pDraggingPed)
        ext::CEntity__RegisterReference(m_pDraggingPed,
                                        &m_pDraggingPed);
}

CEventDraggedOutCar::~CEventDraggedOutCar() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
    if (m_pDraggingPed)
        ext::CEntity__CleanUpOldReference(m_pDraggingPed,
                                          &m_pDraggingPed);
}

int32 CEventDraggedOutCar::GetEventType() const {
    return 7;
}

int32 CEventDraggedOutCar::GetEventPriority() const {
    return 40;
}

int32 CEventDraggedOutCar::GetLifeTime() const {
    return 0;
}

CEvent* CEventDraggedOutCar::CloneEditable() const {
    return new CEventDraggedOutCar(m_pVehicle, m_pDraggingPed,
                                   m_bWasDriver);
}

bool CEventDraggedOutCar::AffectsPed(CPed* ped) const {
    if (!ext::CPed__IsAlive(ped))
        return false;
    return m_pDraggingPed != nullptr;
}

bool CEventDraggedOutCar::AffectsPedGroup(CPedGroup* group) const {
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    CPed* leader = ext::CPedGroupMembership__GetLeader(membership);
    return leader == ext::FindPlayerPed(-1);
}

CEntity* CEventDraggedOutCar::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pDraggingPed);
}

float CEventDraggedOutCar::GetLocalSoundLevel() const {
    return 100.0f;
}
