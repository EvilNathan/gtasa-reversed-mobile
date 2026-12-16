#pragma once

#include "Event.h" // canonical CEvent

// CEventLeaderQuitEnteringCarAsDriver — original
// Event/Events.h:2017 (DWARF, byte_size 0x10), bodies in
// Event/Events.cpp (0x44A268..0x44A2AC) plus inline virtuals
// at 0x609868 and 0x609C40..0x609CB8. All 8 ledger
// CEventLeaderQuitEnteringCarAsDriver symbols are
// reimplemented in EventLeaderQuitEnteringCarAsDriver.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF containing type CEvent), NOT
// CEventEditableResponse: no own members at all, Clone is its
// own slot-5 body and HasEditableResponse stays the inherited
// CEvent false.
//
// Vtable _ZTV35CEventLeaderQuitEnteringCarAsDriver @ 0x836B78
// (address point +0x10), 17 slots TERAMATI from relocations:
// 0 ~D1/D2 (0x44C380, CEvent's shared empty body), 1 ~D0
// (0x609C40), 2 GetEventType (57), 3 GetEventPriority (48),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed (always false),
// 7 AffectsPedGroup, 8..11 inherited CEvent bodies
// (IsCriminalEvent / ReportCriminalEvent /
// HasEditableResponse / GetSourceEntity), 12 TakesPriorityOver
// (always true), 13..16 inherited CEvent bodies
// (GetLocalSoundLevel / DoInformVehicleOccupants / IsValid /
// CanBeInterruptedBySameEvent). No new slots. Declaration
// order below (via the base) reproduces that slot order.
//
// The constructor (Events.h:2020, DWARF) has no ledger
// symbol: it is inlined at every call site in the locked
// build (TERAMATI inline instances at 0x5FE4F0, 0x5FF390,
// 0x5FFCCC, 0x5FFEA0, 0x6000C4, 0x6003D4 and inside Clone at
// 0x609C8C; each is just the CEvent base ctor plus the vtable
// store). It is therefore defined inline here too, so no
// C1/C2 symbol is emitted. There is likewise no
// user-declared destructor in the original (INFERENSI from
// the vtable: slot 0 is CEvent's D2 and only the implicit
// D0 has a ledger symbol), so none is declared here either;
// the implicit destructor overrides CEvent's pure virtual.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the weak vtable reference
// vtLeaderQuit in Task/TaskComplexEnterCar.cpp (which
// hand-constructs this event) must give way to this header
// and the real vtable once this TU is linked in. No other
// local declaration or stub of this class was found in
// source/ or tests/ (TERAMATI by grep).

class CEventLeaderQuitEnteringCarAsDriver : public CEvent {
public:
    // No own members: size stays the CEvent 0x10.

    // Inline in the original (see header note): base ctor
    // only, so m_iAccumulatedTime = 0, m_bIsPersistent =
    // false.
    __attribute__((always_inline))
    CEventLeaderQuitEnteringCarAsDriver() {}

    int32 GetEventType() const override;     // 0x609C64, 57
    int32 GetEventPriority() const override; // 0x609868, 48
    int32 GetLifeTime() const override;      // 0x609C6C, 0
    // 0x609C74. Plain new + ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI). A full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes through
    // it (same pattern as CEventRevived::Clone).
    CEvent* Clone() const override;
    // 0x609CB0. Always false (TERAMATI); the ped argument is
    // not even read, so nullptr is tolerated.
    bool AffectsPed(CPed* ped) const override;
    // 0x44A268. True iff the group's current event wraps an
    // event of type 54 (CEventLeaderEnteredCarAsDriver,
    // TERAMATI type value). See the .cpp for the exact
    // unchecked dereferences.
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44A2A4. Always true, whatever the other event is
    // (quirk TERAMATI; the argument is not read).
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventLeaderQuitEnteringCarAsDriver, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventLeaderQuitEnteringCarAsDriver,
                m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventLeaderQuitEnteringCarAsDriver,
                m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop
