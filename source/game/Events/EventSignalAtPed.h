#pragma once

#include "Event.h" // canonical CEvent (direct base, see below)

// CEventSignalAtPed — original Event/Events.h:2326 (DWARF,
// byte_size 0x20, inherits CEvent directly, NOT
// CEventEditableResponse: DWARF inheritance names CEvent and
// there are no editable-response fields). Only ONE ledger
// symbol exists for this class, IsValid in Event/Events.cpp
// at 0x44AA90, reimplemented in EventSignalAtPed.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No vtable, ctor, dtor or other virtual symbol for this
// class exists in the locked build (TERAMATI: nm and
// relocation grep find only IsValid; nothing references
// 0x44AA90). The DWARF-declared members below (ctor
// Events.h:2329, dtor :2342, GetEventType slot 2 :2350,
// GetEventPriority slot 3 :2351, GetLifeTime slot 4 :2352,
// Clone slot 5 :2353, AffectsPed slot 6 :2354, IsValid
// slot 15 :2358) are therefore declared to match DWARF but
// left undefined here: their bodies/values (event type,
// priority, lifetime, clone/affects behaviour, whether the
// ctor registers a reference on m_pPed) are BELUM TERBUKTI
// in this build. CEventHandler dispatches type 88 to
// ComputeSignalAtPedResponse, which reads m_pPed /
// m_initialPause / m_playAnimAtEnd at 0x10/0x18/0x1C
// (TERAMATI in the reversed handler); that the type value
// is 88 is INFERENSI only. bool8 mangles as unsigned char
// (h), not bool (b); m_playAnimAtEnd is uint8 here.
//
// No integration conflicts found: nothing else in source/
// or tests/ declares or stubs CEventSignalAtPed (TERAMATI
// by grep).

class CEventSignalAtPed : public CEvent {
public:
    CPed* m_pPed;          // 0x10 (DWARF Events.h:2360)
    int32 m_initialPause;  // 0x18 (DWARF Events.h:2361)
    uint8 m_playAnimAtEnd; // 0x1C (DWARF bool8, Events.h:2362)
    // 0x1D..0x1F tail padding

    // Declared per DWARF (CPed*, int32, bool8); no symbol in
    // the locked build, body BELUM TERBUKTI (see header note).
    CEventSignalAtPed(CPed* pPed, int32 initialPause,
                      uint8 playAnimAtEnd);
    ~CEventSignalAtPed() override; // DWARF only, no symbol

    int32 GetEventType() const override;     // slot 2, BELUM TERBUKTI
    int32 GetEventPriority() const override; // slot 3, BELUM TERBUKTI
    int32 GetLifeTime() const override;      // slot 4, BELUM TERBUKTI
    CEvent* Clone() const override;          // slot 5, BELUM TERBUKTI
    bool AffectsPed(CPed* ped) const override; // slot 6, BELUM TERBUKTI
    // 0x44AA90, the only reversed function. With a ped:
    // exactly ped->IsAlive(), ignoring m_pPed, the persistent
    // flag and the lifetime (quirk TERAMATI). With nullptr:
    // the CEvent base rule inlined (persistent, else
    // accumulated time <= GetLifeTime() via vtable slot 4,
    // signed comparison).
    bool IsValid(CPed* ped) const override;
};

VALIDATE_SIZE(CEventSignalAtPed, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSignalAtPed, m_pPed, 0x10);
VALIDATE_OFFSET(CEventSignalAtPed, m_initialPause, 0x18);
VALIDATE_OFFSET(CEventSignalAtPed, m_playAnimAtEnd, 0x1C);
#pragma GCC diagnostic pop
