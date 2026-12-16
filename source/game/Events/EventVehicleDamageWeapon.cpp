#include "EventVehicleDamageWeapon.h"

// CEventVehicleDamageWeapon reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x5EF5EC..0x5EF660 (~D0, GetEventType, CloneEditable) and
// the inline ctor sites. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// ~D0 calls CEventVehicleDamage::~D2 (reference cleanup)
// then tail-calls CEvent::operator delete; the defaulted
// destructor below reproduces that. CloneEditable allocates
// 0x30 via CEvent::operator new (pool, size ignored there),
// runs the base ctor on m_pVehicle (+0x18), m_pInflictor
// (+0x20) and m_eWeaponUsed (+0x28) and stores this class's
// vptr; a full pool returning nullptr is dereferenced
// unchecked by the base ctor call (quirk TERAMATI, same as
// the sibling events).

CEventVehicleDamageWeapon::~CEventVehicleDamageWeapon() = default;

int32 CEventVehicleDamageWeapon::GetEventType() const {
    return 41;
}

CEvent* CEventVehicleDamageWeapon::CloneEditable() const {
    return new CEventVehicleDamageWeapon(m_pVehicle, m_pInflictor,
                                         m_eWeaponUsed);
}
