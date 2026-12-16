#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventLeaderExitedCarAsDriver — original Event/Events.h:1987
// (DWARF, byte_size 0x18), bodies in Event/Events.cpp
// (0x44A1C8..0x44A268) plus inline virtuals at
// 0x45A3AC..0x45A42C. All 8 ledger
// CEventLeaderExitedCarAsDriver symbols are reimplemented in
// EventLeaderExitedCarAsDriver.cpp (destructor inline below)
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No own members (TERAMATI: byte_size stays the
// CEventEditableResponse 0x18 and CloneEditable allocates
// 0x18): unlike the entered-car sibling there is no vehicle
// pointer. The constructor (Events.h:1990, DWARF, no
// arguments) has no ledger symbol: it is inlined at every
// call site in the locked build (TERAMATI inline instances
// at 0x45A408 inside CloneEditable, 0x456E84, 0x5FF9A4,
// 0x6002B0, 0x600774, 0x603A40), so it is defined inline
// here too and no C1/C2 symbol is emitted.
//
// Vtable _ZTV29CEventLeaderExitedCarAsDriver @ 0x82EAB8
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 CEventEditableResponse::~D2 (0x44C380, shared empty body
// — no own D1/D2 symbol exists in the locked build; the
// empty inline destructor below is folded onto the base
// body there, INFERENSI mechanism), 1 ~D0 (0x45A3B4, the
// only own destructor symbol), 2 GetEventType (55),
// 3 GetEventPriority (47), 4 GetLifeTime (0),
// 5 CEventEditableResponse::Clone, 6 AffectsPed (always
// false), 7 AffectsPedGroup, 8/9 CEvent::IsCriminalEvent /
// ReportCriminalEvent (inherited, so not criminal),
// 10 CEventEditableResponse::HasEditableResponse,
// 11 CEvent::GetSourceEntity (inherited, returns nullptr),
// 12 TakesPriorityOver (always true),
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent (all inherited —
// no own override, unlike the entered-car sibling),
// 17 CloneEditable. Declaration order below (via the bases)
// reproduces that slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): weak vtable references
// g_VtblLeaderExited in Events/EventHandler.cpp and
// vtLeaderExited in Task/TaskComplexLeaveCar.cpp and
// Task/TaskComplexEnterCar.cpp (which hand-construct this
// event) must give way to this header and the real vtable
// once this TU is linked in; likewise the weak vtable stubs
// in tests/test_event_handler.cpp, tests/test_bike.cpp and
// tests/collision_stubs.cpp. No other local declaration or
// stub of this class was found in source/ or tests/
// (TERAMATI by grep).

class CEventLeaderExitedCarAsDriver
    : public CEventEditableResponse {
public:
    // No own members: size stays 0x18.

    // Inline in the original (see header note): plain base
    // construction only.
    __attribute__((always_inline))
    CEventLeaderExitedCarAsDriver() = default;
    // D0 0x45A3B4 (weak, inline in the original); D1/D2
    // folded onto the shared empty base body 0x44C380.
    ~CEventLeaderExitedCarAsDriver() override {}

    int32 GetEventType() const override;     // 0x45A3D8, 55
    int32 GetEventPriority() const override; // 0x45A3AC, 47
    int32 GetLifeTime() const override;      // 0x45A3E0, 0
    // 0x45A3F0. Through the plain ctor, so the editable
    // fields reset (task 200, facial -1, witnessed true,
    // accumulated time 0) instead of being copied; Clone()
    // (inherited) copies them over afterwards. A full event
    // pool makes CEvent::operator new return nullptr and
    // the original inlined ctor then writes through it
    // (quirk TERAMATI, same pattern as the other editable
    // events; the canonical noexcept declaration lets our
    // compiler guard that path and return nullptr instead).
    CEvent* CloneEditable() const override;
    // 0x45A3E8. Always false (TERAMATI); only
    // AffectsPedGroup can be true.
    bool AffectsPed(CPed* ped) const override;
    // 0x44A1D0. See EventLeaderExitedCarAsDriver.cpp for the
    // exact gate order and quirks (a follower still in the
    // leader's vehicle, or still trying to enter a car as
    // passenger, makes this true; the leader slot [7] is
    // never examined as a follower and m_followLeader is
    // never consulted).
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44A1C8. Always true, whatever the other event is
    // (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventLeaderExitedCarAsDriver, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventLeaderExitedCarAsDriver,
                m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventLeaderExitedCarAsDriver,
                m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventLeaderExitedCarAsDriver,
                m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventLeaderExitedCarAsDriver, m_iTaskType,
                0xE);
VALIDATE_OFFSET(CEventLeaderExitedCarAsDriver,
                m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
