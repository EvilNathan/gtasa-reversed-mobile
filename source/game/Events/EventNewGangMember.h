#pragma once

#include "Event.h" // canonical CEvent

// CEventNewGangMember — original Event/Events.h:2464
// (DWARF, byte_size 0x18), inline virtuals at
// 0x5C999C..0x5C9AE4. All 7 ledger CEventNewGangMember
// symbols are reimplemented in EventNewGangMember.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Base is CEvent directly (DWARF inheritance, public), NOT
// CEventEditableResponse: there is no CloneEditable slot
// and HasEditableResponse stays the CEvent body (false).
// The new gang member ped is m_pPed at 0x10 (DWARF
// Events.h:2495, public).
//
// Vtable _ZTV19CEventNewGangMember @ 0x8331D0 (address
// point +0x10), 17 slots TERAMATI from relocations:
// 0 ~D1/D2 (0x5C9A34 is D0; D2 0x5C99F4), 1 ~D0,
// 2 GetEventType (90), 3 GetEventPriority (42),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed (always true),
// 7..16 inherited CEvent bodies (AffectsPedGroup,
// IsCriminalEvent, ReportCriminalEvent,
// HasEditableResponse, GetSourceEntity — returns nullptr,
// so m_pPed is NOT the source entity, quirk —
// TakesPriorityOver, GetLocalSoundLevel,
// DoInformVehicleOccupants, IsValid,
// CanBeInterruptedBySameEvent). Declaration order below
// (via the base) reproduces that slot order.
//
// The constructor (Events.h:2467, DWARF) has no ledger
// symbol: it is inlined at every call site in the locked
// build (TERAMATI inline instances inside Clone at
// 0x5C9AAC and in Peds/PlayerPed.cpp). It is therefore
// defined inline here too, so no C1/C2 symbol is emitted;
// it registers a reference on a non-null ped.
//
// Integration conflicts (dedupe when integrating, do not
// edit those files from here): the weak vtable reference
// ext_EventNewGangMemberVtable in Peds/PlayerPed.cpp
// (which hand-constructs this event by overwriting a
// CEvent vtable) and the matching weak vtable stubs in
// tests/test_player_ped.cpp, tests/test_bike.cpp and
// tests/collision_stubs.cpp must give way to this header
// and the real vtable once this TU is linked in.

namespace event_new_gang_member_detail {
// Asm-labelled external for the inline constructor below,
// original mangled name (CEntity::RegisterReference,
// 0x4F3B58). CPed stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
} // namespace event_new_gang_member_detail

class CEventNewGangMember : public CEvent {
public:
    CPed* m_pPed; // 0x10 (DWARF Events.h:2495, public)

    // Inline in the original (see header note). Param name
    // INFERENSI (DWARF leaves it unnamed).
    __attribute__((always_inline))
    CEventNewGangMember(CPed* pPed) : m_pPed(pPed) {
        if (m_pPed)
            event_new_gang_member_detail::RegisterReference(
                m_pPed, &m_pPed);
    }
    ~CEventNewGangMember() override; // D1/D2 0x5C99F4,
                                      // D0 0x5C9A34

    int32 GetEventType() const override;     // 0x5C9A7C, 90
    int32 GetEventPriority() const override; // 0x5C999C, 42
    int32 GetLifeTime() const override;      // 0x5C9A84, 0
    // 0x5C9A8C. Through the plain (inlined) ctor, so
    // accumulated time / persistence reset instead of being
    // copied; a full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes
    // through it (quirk TERAMATI).
    CEvent* Clone() const override;
    // 0x5C9AE4. Always true, whatever ped is asked about
    // (even nullptr; the argument is not read, quirk
    // TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventNewGangMember, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventNewGangMember, m_pPed, 0x10);
#pragma GCC diagnostic pop
