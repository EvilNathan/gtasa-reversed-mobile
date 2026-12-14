#pragma once

#include "Event.h" // canonical CEvent

// CEventVehicleHitAndRun — original Event/Events.h:986 (DWARF,
// byte_size 0x20, inherits CEvent directly), bodies in
// Event/Events.cpp plus inline virtuals at 0x44D4C0..0x44D670.
// All 13 ledger CEventVehicleHitAndRun symbols are
// reimplemented in EventVehicleHitAndRun.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV22CEventVehicleHitAndRun @ 0x82D560 (address
// point +0x10), 17 slots TERAMATI from relocations: the CEvent
// slots with 0/1 ~D1/~D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 5 Clone, 6 AffectsPed, 8 IsCriminalEvent,
// 9 ReportCriminalEvent and 13 GetLocalSoundLevel overridden;
// the rest are inherited CEvent bodies.
//
// Member names are INFERENSI (DWARF member DIEs not read);
// offsets/types are TERAMATI from the ctor/dtor disassembly.

class CPed;
class CVehicle;

class CEventVehicleHitAndRun : public CEvent {
public:
    CPed* m_pPed;         // 0x10 (the ped that was hit, INFERENSI)
    CVehicle* m_pVehicle; // 0x18

    // 0x44712C. Registers references vehicle-first, then ped,
    // with NO null check on either (quirk TERAMATI: a null
    // ped/vehicle is dereferenced by RegisterReference).
    CEventVehicleHitAndRun(CPed* ped, CVehicle* vehicle);
    // 0x447180 / D0 0x4471D4. Cleans up vehicle, then ped,
    // each only when non-null.
    ~CEventVehicleHitAndRun() override;

    int32 GetEventType() const override;     // 0x44D4C0, 14
    int32 GetEventPriority() const override; // 0x44D4C8, 14
    int32 GetLifeTime() const override;      // 0x44D4D0, 0
    // 0x44D4D8. Pool-allocates and re-runs the ctor on the same
    // ped/vehicle (base fields reset, references re-registered).
    CEvent* Clone() const override;
    // 0x44D5B0. Tail-calls ped->IsAlive(); `this` and both
    // members are ignored (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44D5B8. True iff the vehicle's driver (CVehicle+0x5A0)
    // exists and IsPlayer(). m_pVehicle is dereferenced
    // unchecked (quirk TERAMATI).
    bool IsCriminalEvent() const override;
    // 0x44D5E8. The ped argument is ignored (quirk TERAMATI).
    // When IsCriminalEvent() (virtual dispatch), registers
    // CRIME_RUNOVER_COP (11) if m_pPed's ped type
    // (CPed+0x720) is 6, else CRIME_RUNOVER_PED (10), at the
    // vehicle's position with the driver pointer passed as
    // the crime id (INFERENSI cast), policeDontReallyCare
    // false, on FindPlayerWanted(-1).
    void ReportCriminalEvent(CPed* ped) const override;
    float GetLocalSoundLevel() const override; // 0x44D664, 100
};

VALIDATE_SIZE(CEventVehicleHitAndRun, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleHitAndRun, m_pPed, 0x10);
VALIDATE_OFFSET(CEventVehicleHitAndRun, m_pVehicle, 0x18);
#pragma GCC diagnostic pop
