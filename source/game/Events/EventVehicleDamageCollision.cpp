#include "EventVehicleDamageCollision.h"

// CEventVehicleDamageCollision reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x681380..0x6813F4 (~D0, GetEventType, CloneEditable) and
// the inline ctor sites. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// ~D0 calls CEventVehicleDamage::~D2 (reference cleanup,
// PLT/GOT _ZN19CEventVehicleDamageD2Ev) then tail-calls
// CEvent::operator delete (_ZN6CEventdlEPv); the defaulted
// destructor below reproduces that. CloneEditable allocates
// 0x30 via CEvent::operator new (_ZN6CEventnwEm, pool, size
// ignored there), runs the base ctor
// (_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType)
// on m_pVehicle (+0x18), m_pInflictor (+0x20) and
// m_eWeaponUsed (+0x28, loaded before the allocation result
// is moved into place) and stores this class's vptr
// (_ZTV28CEventVehicleDamageCollision + 0x10); a full pool
// returning nullptr is dereferenced unchecked by the base
// ctor call (quirk TERAMATI, same as the sibling events).

CEventVehicleDamageCollision::~CEventVehicleDamageCollision() =
    default;

int32 CEventVehicleDamageCollision::GetEventType() const {
    return 73;
}

CEvent* CEventVehicleDamageCollision::CloneEditable() const {
    return new CEventVehicleDamageCollision(m_pVehicle, m_pInflictor,
                                            m_eWeaponUsed);
}
