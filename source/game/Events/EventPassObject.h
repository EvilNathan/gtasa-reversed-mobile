#pragma once

#include "Event.h" // canonical CEvent (direct base, see below)

// CEventPassObject — original Event/Events.h:2420 (DWARF,
// byte_size 0x20, inherits CEvent directly, NOT
// CEventEditableResponse: Clone calls CEvent::CEvent and the
// vtable has only the 17 CEvent slots, no CloneEditable).
// Inline virtuals at 0x630EB8..0x6310CC plus IsValid in
// Event/Events.cpp at 0x44AB28. All 8 ledger CEventPassObject
// symbols are reimplemented in EventPassObject.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV16CEventPassObject @ 0x838E70 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x630EC0), 1 ~D0 (0x631008), 2 GetEventType (89),
// 3 GetEventPriority (11), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..14 inherited CEvent bodies (so
// HasEditableResponse false, GetSourceEntity nullptr — m_pPed
// is NOT the source entity), 15 IsValid, 16 inherited
// CanBeInterruptedBySameEvent (false).
//
// The constructor (Events.h:2423, DWARF: CPed*, bool8) has no
// ledger symbol: it is inlined at every call site in the
// locked build (TERAMATI inline instances at 0x6290F4 and
// 0x62B028 in TaskGangs.cpp, 0x631088 inside Clone). It is
// therefore defined inline here too, so no C1/C2 symbol is
// emitted. bool8 mangles as unsigned char (h), not bool (b).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the weak vtable references
// vtEventPassObject in Task/TaskComplexGangLeader.cpp and
// Task/TaskComplexGangFollower.cpp (which hand-construct this
// event: CEvent ctor, vptr, m_pPed + RegisterReference,
// m_isPasser = 0) must give way to this header and the real
// vtable once this TU is linked in.

namespace event_pass_object_detail {
// Asm-labelled external for the inline constructor below,
// original mangled name (CEntity::RegisterReference,
// 0x4F3B58). CPed stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
} // namespace event_pass_object_detail

class CEventPassObject : public CEvent {
public:
    CPed* m_pPed;     // 0x10 (DWARF Events.h:2453, public)
    uint8 m_isPasser; // 0x18 (DWARF bool8, Events.h:2454)
    // 0x19..0x1F tail padding

    // Inline in the original (see header note). Registers a
    // reference on a non-null ped (TERAMATI null-check inside
    // Clone at 0x6310A4; the gang-leader site passes a ped
    // already proven non-null and the check is optimised away
    // there). Param names INFERENSI (DWARF leaves them
    // unnamed); m_isPasser is stored verbatim, any uint8.
    __attribute__((always_inline))
    CEventPassObject(CPed* pPed, uint8 isPasser)
        : m_pPed(pPed), m_isPasser(isPasser) {
        if (m_pPed)
            event_pass_object_detail::RegisterReference(m_pPed,
                                                        &m_pPed);
    }
    ~CEventPassObject() override; // D1/D2 0x630EC0,
                                   // D0 0x631008

    int32 GetEventType() const override;     // 0x631050, 89
    int32 GetEventPriority() const override; // 0x630EB8, 11
    int32 GetLifeTime() const override;      // 0x631058, 0
    // 0x631060. Through the plain ctor, so accumulated time /
    // persistent reset instead of being copied (quirk
    // TERAMATI). A full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes through
    // it (quirk TERAMATI, same pattern as the other events).
    CEvent* Clone() const override;
    // 0x6310C8. Always true, even for a null/dead ped (quirk
    // TERAMATI); the ped argument is never inspected.
    bool AffectsPed(CPed* ped) const override;
    // 0x44AB28. With a ped: exactly ped->IsAlive(), ignoring
    // m_pPed, persistent and lifetime (quirk TERAMATI). With
    // nullptr: the CEvent base rule inlined (persistent, else
    // accumulated time <= GetLifeTime() via the vtable).
    bool IsValid(CPed* ped) const override;
};

VALIDATE_SIZE(CEventPassObject, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPassObject, m_pPed, 0x10);
VALIDATE_OFFSET(CEventPassObject, m_isPasser, 0x18);
#pragma GCC diagnostic pop
