#pragma once

#include "Event.h" // canonical CEvent

// CEventAreaCodes — original Event/Events.h:3214 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44C5F8 and 0x44EE7C..0x44EF50. All 11 ledger
// CEventAreaCodes symbols are reimplemented in
// EventAreaCodes.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (not editable-response): no
// CloneEditable slot. Vtable _ZTV15CEventAreaCodes @ 0x82E7A8
// (address point +0x10), 17 slots TERAMATI from relocations:
// 0 ~D1/D2, 1 ~D0, 2 GetEventType (67), 3 GetEventPriority
// (55), 4 GetLifeTime (0), 5 Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent, 10 CEvent::HasEditableResponse,
// 11 CEvent::GetSourceEntity (null, quirk: m_pTargetPed is
// not reported), 12 TakesPriorityOver,
// 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-label ctor/dtor externals in
// Task/TaskComplexKillPedOnFoot.cpp,
// Task/TaskComplexGotoDoorAndOpen.cpp and
// Control/EntryExit.cpp, plus weak ctor/dtor stubs in
// tests/collision_stubs.cpp and the matching test files,
// must be dropped in favour of this header.

class CEventAreaCodes : public CEvent {
public:
    // Protected in the original (DWARF Events.h:3239); public
    // here so VALIDATE_OFFSET and host tests can name it.
    CPed* m_pTargetPed; // 0x10

    // 0x44BAFC. Registers a reference on pTargetPed when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventAreaCodes(CPed* pTargetPed);
    ~CEventAreaCodes() override; // D1/D2 0x44C330, D0 0x44BB30

    int32 GetEventType() const override;     // 0x44EE7C, 67
    int32 GetEventPriority() const override; // 0x44C5F8, 55
    int32 GetLifeTime() const override;      // 0x44EE84, 0
    // 0x44EE8C. Through the plain ctor, so accumulated time /
    // persistence reset instead of being copied (quirk).
    CEvent* Clone() const override;
    // 0x44BBB8. See EventAreaCodes.cpp for the exact gate
    // order and quirks (1101 only tried when a 1000 task with
    // a different target exists; area code 13 on either side
    // blocks; equal area codes block).
    bool AffectsPed(CPed* ped) const override;
    // 0x44BCBC. True at once when the other event is
    // temporary; else priority >= (equal priority wins).
    bool TakesPriorityOver(const CEvent& other) const override;

    // Inline getter declared in the original header
    // (Events.h:3235, DWARF); no ledger symbol.
    CPed* GetTargetPed() const { return m_pTargetPed; }
};

VALIDATE_SIZE(CEventAreaCodes, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventAreaCodes, m_pTargetPed, 0x10);
#pragma GCC diagnostic pop
