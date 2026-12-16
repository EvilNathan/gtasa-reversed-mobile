#pragma once

#include "Event.h" // canonical CEvent (direct base, see below)

// CEventCreatePartnerTask — original Event/Events.h:2658
// (DWARF, byte_size 0x28, inherits CEvent directly, NOT
// CEventEditableResponse: Clone calls CEvent::CEvent and the
// vtable has only the 17 CEvent slots, no CloneEditable).
// Inline virtuals at 0x5B40F0..0x5B4218. All 7 ledger
// CEventCreatePartnerTask symbols are reimplemented in
// EventCreatePartnerTask.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV23CEventCreatePartnerTask @ 0x8325F0 (address
// point +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x5B40F8), 1 ~D0 (0x5B4138), 2 GetEventType (70),
// 3 GetEventPriority (6), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies (so
// HasEditableResponse false, GetSourceEntity nullptr —
// m_pPartner is NOT the source entity, quirk TERAMATI).
//
// The constructor (Events.h:2661, DWARF: int32, CPed*, bool8,
// float; mangling _ZN23CEventCreatePartnerTaskC2EiP4CPedhf)
// has no ledger symbol: it is inlined at every call site in
// the locked build (TERAMATI inline instances in PedGroup.cpp
// and TaskGangs.cpp, and inside Clone at 0x5B41C4). It is
// therefore defined inline here too, so no C1/C2 symbol is
// emitted. bool8 mangles as unsigned char (h), not bool (b).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the weak vtable references
// ext_vtCreatePartnerTask in Peds/GroupEventHandler.cpp
// (hand-constructs this event on the stack: CEvent ctor, vptr,
// fields at +0x10/+0x18/+0x20/+0x24, RegisterReference) and
// vtEventCreatePartnerTask in Task/TaskComplexGangLeader.cpp
// (same hand construction, m_meetDist bits 0x3F000000), plus
// the VT stub in tests/test_group_event_handler.cpp, must
// give way to this header and the real vtable once this TU
// is linked in. EventHandler.cpp reads m_type/m_pPartner/
// m_isLeader/m_meetDist at +0x10/+0x18/+0x20/+0x24 directly;
// those offsets match the members below.

namespace event_create_partner_task_detail {
// Asm-labelled external for the inline constructor below,
// original mangled name (CEntity::RegisterReference,
// 0x4F3B58). CPed stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
} // namespace event_create_partner_task_detail

class CEventCreatePartnerTask : public CEvent {
public:
    int32 m_type;     // 0x10 (DWARF Events.h:2692, public)
    CPed* m_pPartner; // 0x18 (DWARF Events.h:2693)
    uint8 m_isLeader; // 0x20 (DWARF bool8, Events.h:2694)
    float m_meetDist; // 0x24 (DWARF Events.h:2695)
    // 0x21..0x23 padding between m_isLeader and m_meetDist

    // Inline in the original (see header note). Registers a
    // reference on a non-null partner (TERAMATI null-check
    // inside Clone at 0x5B41EC). Param names INFERENSI (DWARF
    // leaves them unnamed); m_isLeader is stored verbatim,
    // any uint8, not masked to 0/1.
    __attribute__((always_inline))
    CEventCreatePartnerTask(int32 type, CPed* pPartner,
                            uint8 isLeader, float meetDist)
        : m_type(type), m_pPartner(pPartner),
          m_isLeader(isLeader), m_meetDist(meetDist) {
        if (m_pPartner)
            event_create_partner_task_detail::RegisterReference(
                m_pPartner, &m_pPartner);
    }
    ~CEventCreatePartnerTask() override; // D1/D2 0x5B40F8,
                                          // D0 0x5B4138

    int32 GetEventType() const override;     // 0x5B4180, 70
    int32 GetEventPriority() const override; // 0x5B40F0, 6
    int32 GetLifeTime() const override;      // 0x5B4188, 0
    // 0x5B4190. Through the plain ctor, so accumulated time /
    // persistent reset instead of being copied (quirk
    // TERAMATI); m_isLeader is copied as a raw uint8. A full
    // event pool makes CEvent::operator new return nullptr
    // and the inlined ctor then writes through it (quirk
    // TERAMATI, same pattern as the other events).
    CEvent* Clone() const override;
    // 0x5B4210. Always true, even for a null/dead ped or a
    // null partner (quirk TERAMATI); neither ped is inspected.
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventCreatePartnerTask, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventCreatePartnerTask, m_type, 0x10);
VALIDATE_OFFSET(CEventCreatePartnerTask, m_pPartner, 0x18);
VALIDATE_OFFSET(CEventCreatePartnerTask, m_isLeader, 0x20);
VALIDATE_OFFSET(CEventCreatePartnerTask, m_meetDist, 0x24);
#pragma GCC diagnostic pop
