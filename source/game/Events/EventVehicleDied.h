#pragma once

#include "Event.h" // canonical base (size 0x10)

// CEventVehicleDied — original Event/Events.h:1814 (DWARF,
// byte_size 0x20, inherits CEvent directly, NOT
// CEventEditableResponse), bodies in Event/Events.cpp plus
// inline virtuals at 0x44E28C..0x44E368. All 10 ledger
// CEventVehicleDied symbols are reimplemented in
// EventVehicleDied.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV17CEventVehicleDied @ 0x82DF18 (address point
// +0x10), 17 slots TERAMATI from relocations: the CEvent slots
// with overrides at 0/1 ~D1/D2/D0, 2 GetEventType,
// 3 GetEventPriority, 4 GetLifeTime, 5 Clone and 6 AffectsPed;
// the rest are inherited CEvent bodies (no slot 17
// CloneEditable). Declaration order below (via the base)
// reproduces that slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the local stand-in class in
// Vehicles/Vehicle.cpp (char pad[0x38], larger than the real
// 0x20) plus the weak C1/D1 stubs in tests/test_vehicle.cpp
// and tests/collision_stubs.cpp must be dropped in favour of
// this header. DWARF also declares a non-virtual
// GetDeadVehicle() (Events.h:1828) with no ledger symbol
// (inlined everywhere, INFERENSI); it is not declared here.

class CVehicle;

class CEventVehicleDied : public CEvent {
public:
    // DWARF Events.h:1836-1837; public here so VALIDATE_OFFSET
    // and host tests can name them (original access BELUM
    // TERBUKTI, no DW_AT_accessibility on the member DIEs, and
    // no DW_AT_mutable on m_bLeavingVehicle even though the
    // const AffectsPed writes it — see the .cpp). Access does
    // not affect ABI.
    CVehicle* m_pDeadVehicle; // 0x10
    bool m_bLeavingVehicle;   // 0x18
    // 0x19..0x1F tail padding

    // 0x449E68. Registers a reference on the vehicle
    // UNCONDITIONALLY, even when it is null (quirk TERAMATI;
    // unlike CEventVehicleOnFire, there is no null check
    // before the tail call to RegisterReference).
    CEventVehicleDied(CVehicle* deadVehicle);
    ~CEventVehicleDied() override; // D1/D2 0x449E98, D0 0x449EC0

    int32 GetEventType() const override;     // 0x44E28C, 35
    int32 GetEventPriority() const override; // 0x44E294, 72
    int32 GetLifeTime() const override;      // 0x44E29C, 0
    // 0x44E2A4. Plain re-construction: m_bLeavingVehicle and
    // the accumulated time reset instead of being copied
    // (quirk TERAMATI).
    CEvent* Clone() const override;
    // 0x449F48. False when the ped is not IsAlive. Unless
    // m_bLeavingVehicle is already cached true, the ped's task
    // manager (intelligence +0x538, manager at +0x08, both
    // dereferenced unchecked) is asked for an active task of
    // type 704 (leave-car, INFERENSI name) and the result is
    // cached into m_bLeavingVehicle, mutating this const
    // object (quirk TERAMATI); with no such task the ped must
    // have the bInVehicle flag (bit 0 of byte +0x585) set.
    // Finally the ped is affected iff m_pDeadVehicle is
    // non-null and equals the ped's vehicle (+0x708,
    // INFERENSI name). A cached-true m_bLeavingVehicle skips
    // the task and in-vehicle checks entirely, so a ped no
    // longer leaving or in any vehicle can still be affected
    // as long as +0x708 still matches (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventVehicleDied, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleDied, m_pDeadVehicle, 0x10);
VALIDATE_OFFSET(CEventVehicleDied, m_bLeavingVehicle, 0x18);
#pragma GCC diagnostic pop
