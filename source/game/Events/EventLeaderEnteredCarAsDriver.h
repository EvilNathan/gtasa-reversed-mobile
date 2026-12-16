#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventLeaderEnteredCarAsDriver — original Event/Events.h:1944
// (DWARF, byte_size 0x20), bodies in Event/Events.cpp
// (0x449FE0..0x44A1C8) plus inline virtuals at
// 0x42474C..0x42485C. All 10 ledger
// CEventLeaderEnteredCarAsDriver symbols are reimplemented in
// EventLeaderEnteredCarAsDriver.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI
// / BELUM TERBUKTI.
//
// Vtable _ZTV30CEventLeaderEnteredCarAsDriver @ 0x82BEB0
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2 (0x424754), 1 ~D0 (0x42479C), 2 GetEventType (54),
// 3 GetEventPriority (46), 4 GetLifeTime (0),
// 5 CEventEditableResponse::Clone, 6 AffectsPed (always false),
// 7 AffectsPedGroup, 8/9 CEvent::IsCriminalEvent /
// ReportCriminalEvent (inherited, so not criminal),
// 10 CEventEditableResponse::HasEditableResponse,
// 11 CEvent::GetSourceEntity (inherited, returns nullptr —
// the vehicle is NOT the source entity), 12 TakesPriorityOver
// (always true), 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid
// (all inherited), 16 CanBeInterruptedBySameEvent (true),
// 17 CloneEditable. Declaration order below (via the bases)
// reproduces that slot order.
//
// The constructor (Events.h:1947, DWARF) has no ledger symbol:
// it is inlined at every call site in the locked build
// (TERAMATI inline instances at 0x4235B4, 0x4236D8, 0x424824
// inside CloneEditable, 0x5FE054, 0x611378). It is therefore
// defined inline here too, so no C1/C2 symbol is emitted.
// GetVehicle (Events.h:1975, DWARF) likewise has no ledger
// symbol; its body is INFERENSI (plain member return).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the weak vtable reference
// vtLeaderEntered in Task/TaskComplexEnterCar.cpp (which
// hand-constructs this event) must give way to this header
// and the real vtable once this TU is linked in. No other
// local declaration or stub of this class was found in
// source/ or tests/ (TERAMATI by grep).

class CVehicle;

namespace event_leader_entered_car_as_driver_detail {
// Asm-labelled external for the inline constructor below,
// original mangled name (CEntity::RegisterReference,
// 0x4F3B58). CVehicle stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
} // namespace event_leader_entered_car_as_driver_detail

class CEventLeaderEnteredCarAsDriver
    : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:1982); public
    // here so VALIDATE_OFFSET and host tests can name it.
    // Access does not affect ABI.
    CVehicle* m_pVehicle; // 0x18

    // Inline in the original (see header note). Registers a
    // reference on a non-null vehicle (TERAMATI at the
    // CloneEditable / TaskCar inline sites, which null-check;
    // one script site passes a vehicle already proven
    // non-null and the check is optimised away there).
    // Param name INFERENSI (DWARF leaves it unnamed).
    __attribute__((always_inline))
    CEventLeaderEnteredCarAsDriver(CVehicle* pVehicle)
        : m_pVehicle(pVehicle) {
        if (m_pVehicle)
            event_leader_entered_car_as_driver_detail::
                RegisterReference(m_pVehicle, &m_pVehicle);
    }
    ~CEventLeaderEnteredCarAsDriver() override; // D1/D2
        // 0x424754, D0 0x42479C

    int32 GetEventType() const override;     // 0x4247E4, 54
    int32 GetEventPriority() const override; // 0x42474C, 46
    int32 GetLifeTime() const override;      // 0x4247EC, 0
    // 0x424804. Through the plain ctor, so the editable
    // fields reset (task 200, facial -1, witnessed true,
    // accumulated time 0) instead of being copied; Clone()
    // (inherited) copies them over afterwards. A full event
    // pool makes CEvent::operator new return nullptr and the
    // inlined ctor then writes through it (quirk TERAMATI,
    // same pattern as the other editable events).
    CEvent* CloneEditable() const override;
    // 0x4247F4. Always false (TERAMATI); only
    // AffectsPedGroup can be true.
    bool AffectsPed(CPed* ped) const override;
    // 0x449FE8. See EventLeaderEnteredCarAsDriver.cpp for the
    // exact gate order and quirks (any follower not yet in
    // the leader's vehicle, or still leaving a car, makes
    // this true; the leader slot [7] is never examined).
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x449FE0. Always true, whatever the other event is
    // (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
    // 0x4247FC. Always true (TERAMATI).
    bool CanBeInterruptedBySameEvent() const override;

    // Events.h:1975, inline in the original (no ledger
    // symbol); body INFERENSI.
    CVehicle* GetVehicle() const { return m_pVehicle; }
};

VALIDATE_SIZE(CEventLeaderEnteredCarAsDriver, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventLeaderEnteredCarAsDriver, m_pVehicle,
                0x18);
#pragma GCC diagnostic pop
