#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventVehicleThreat — original Event/Events.h:1630 (DWARF,
// byte_size 0x20, inherits CEventEditableResponse), bodies in
// Event/Events.cpp plus inline virtuals at 0x44DE8C..0x44DF74.
// All 10 ledger CEventVehicleThreat symbols (8 distinct bodies;
// C1/C2 and D1/D2 share addresses) are reimplemented in
// EventVehicleThreat.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV19CEventVehicleThreat @ 0x82DC08 (address point
// +0x10), 18 slots TERAMATI from relocations: the 17 CEvent
// slots plus slot 17 CloneEditable, with overrides at 0/1
// ~D1/D2/D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 6 AffectsPed and 17 CloneEditable; slots 5 Clone and 10
// HasEditableResponse are the CEventEditableResponse bodies,
// the rest inherited CEvent bodies (so GetSourceEntity returns
// nullptr — the threat vehicle is NOT the source entity).
// Declaration order below (via the bases) reproduces that slot
// order.
//
// Integration conflicts: none found — no other source/test file
// references CEventVehicleThreat (TERAMATI by grep at reversal
// time).

class CVehicle;

class CEventVehicleThreat : public CEventEditableResponse {
public:
    // DWARF Events.h:1652, protected in the original; public
    // here so VALIDATE_OFFSET and host tests can name it.
    // Access does not affect ABI.
    CVehicle* m_pThreatVehicle; // 0x18

    // 0x44850C. Registers a reference on a non-null vehicle.
    CEventVehicleThreat(CVehicle* threatVehicle);
    ~CEventVehicleThreat() override; // D1/D2 0x448548, D0 0x448570

    int32 GetEventType() const override;     // 0x44DE8C, 30
    int32 GetEventPriority() const override; // 0x44DE94, 19
    int32 GetLifeTime() const override;      // 0x44DE9C, 0
    // 0x44DEA4. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x4485F8. A bare tail call to CPed::IsAlive: the threat
    // vehicle (and `this` generally) is never examined, so a
    // live ped is affected even with a null vehicle, and ped is
    // never null-checked (quirks TERAMATI).
    bool AffectsPed(CPed* ped) const override;

    // Inline getter declared in the original header
    // (Events.h:1645, DWARF); no ledger symbol.
    CVehicle* GetThreatVehicle() const { return m_pThreatVehicle; }
};

VALIDATE_SIZE(CEventVehicleThreat, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleThreat, m_pThreatVehicle, 0x18);
#pragma GCC diagnostic pop
