#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventVehicleOnFire — original Event/Events.h:2108 (DWARF,
// byte_size 0x20, inherits CEventEditableResponse), bodies in
// Event/Events.cpp plus inline virtuals at 0x44E36C..0x44E460.
// All 11 ledger CEventVehicleOnFire symbols are reimplemented
// in EventVehicleOnFire.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV19CEventVehicleOnFire @ 0x82DFB0 (address point
// +0x10), 18 slots TERAMATI from relocations: the 17 CEvent
// slots plus slot 17 CloneEditable, with overrides at 0/1
// ~D1/D2/D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 6 AffectsPed, 13 GetLocalSoundLevel and 17 CloneEditable;
// slots 5 Clone and 10 HasEditableResponse are the
// CEventEditableResponse bodies, the rest inherited CEvent
// bodies. Declaration order below (via the bases) reproduces
// that slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled C1/D1 externals for this
// class in Vehicles/Automobile.cpp, Vehicles/Bike.cpp and
// Vehicles/Boat.cpp (the latter with a 0x30 stack pad, larger
// than the real 0x20) plus their test stubs must be dropped in
// favour of this header. DWARF also declares a non-virtual
// GetVehicleOnFire() (Events.h:2128) with no ledger symbol
// (inlined everywhere, INFERENSI); it is not declared here.

class CVehicle;

class CEventVehicleOnFire : public CEventEditableResponse {
public:
    // DWARF Events.h:2132; public here so VALIDATE_OFFSET and
    // host tests can name it (original access BELUM TERBUKTI,
    // no DW_AT_accessibility on the member DIE). Access does
    // not affect ABI.
    CVehicle* m_pVehicleOnFire; // 0x18

    // 0x44A338. Registers a reference on a non-null vehicle.
    CEventVehicleOnFire(CVehicle* vehicleOnFire);
    ~CEventVehicleOnFire() override; // D1/D2 0x44A374, D0 0x44A39C

    int32 GetEventType() const override;     // 0x44E36C, 79
    int32 GetEventPriority() const override; // 0x44E374, 54
    int32 GetLifeTime() const override;      // 0x44E37C, 0
    // 0x44E390. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x44A424. False when there is no vehicle, when the ped
    // is in a different vehicle (m_pMyVehicle +0x708 non-null,
    // != m_pVehicleOnFire, bInVehicle flag bit 8 at +0x584),
    // when the ped IsPlayer, or when not IsAlive. A grouped
    // non-leader ped with bInVehicle set is also unaffected,
    // yet any remaining bInVehicle ped is affected with no
    // distance check at all (quirks TERAMATI; the same flag
    // bit is re-read as byte +0x585 bit 0). Otherwise the 3D
    // squared distance to the vehicle must be <= 100 (radius
    // 10, INFERENSI), NaN yielding false.
    bool AffectsPed(CPed* ped) const override;
    float GetLocalSoundLevel() const override; // 0x44E384, 60
};

VALIDATE_SIZE(CEventVehicleOnFire, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleOnFire, m_pVehicleOnFire, 0x18);
#pragma GCC diagnostic pop
