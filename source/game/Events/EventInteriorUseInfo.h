#pragma once

#include "Event.h" // canonical CEvent (direct base, see below)

// CEventInteriorUseInfo — original Event/Events.h:2253
// (DWARF, byte_size 0x28, inherits CEvent directly, NOT
// CEventEditableResponse: Clone/D0 call CEvent::CEvent /
// CEvent::~CEvent and the vtable has only the 17 CEvent
// slots, no CloneEditable). Inline virtuals at
// 0x6437B0..0x64385C plus IsValid in Event/Events.cpp at
// 0x44AA44. All 7 ledger CEventInteriorUseInfo symbols are
// reimplemented in EventInteriorUseInfo.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV21CEventInteriorUseInfo @ 0x83A0D0 (address
// point +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, shared with CEvent), 1 ~D0 (0x6437B8),
// 2 GetEventType (81), 3 GetEventPriority (9),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed, 7..14 inherited
// CEvent bodies (so HasEditableResponse false,
// GetSourceEntity nullptr), 15 IsValid, 16 inherited
// CanBeInterruptedBySameEvent (false). Type 81 name
// EVENT_INTERIOR_USE_INFO is INFERENSI.
//
// The constructor (Events.h:2256, DWARF: InteriorInfo_t*,
// Interior_c*, int32, bool8) has no ledger symbol: it is
// inlined at every call site in the locked build (TERAMATI
// inline instances at 0x641328 in Task/TaskInterior.cpp and
// 0x64381C inside Clone). It is therefore defined inline
// here too, so no C1/C2 symbol is emitted. bool8 mangles as
// unsigned char (h), not bool (b); the field is uint8 here
// (DWARF bool8, Events.h:2281), stored verbatim.
//
// No integration conflicts found: nothing else in source/
// or tests/ declares or stubs CEventInteriorUseInfo.
// InteriorInfo_t / Interior_c are owned by Core/Interior.h
// (struct / class there); only forward-declared here, with
// matching kind, so both headers can coexist.

struct InteriorInfo_t;
class Interior_c;

class CEventInteriorUseInfo : public CEvent {
public:
    InteriorInfo_t* m_pInteriorInfo; // 0x10 (DWARF Events.h:2278)
    Interior_c* m_pInterior;         // 0x18 (DWARF Events.h:2279)
    int32 m_duration;                // 0x20 (DWARF Events.h:2280)
    uint8 m_doInstantly; // 0x24 (DWARF bool8, Events.h:2281)
    // 0x25..0x27 tail padding

    // Inline in the original (see header note). Plain field
    // stores, no reference registration (TERAMATI at both
    // inline sites). Param names INFERENSI (DWARF leaves
    // them unnamed); m_doInstantly is any uint8.
    __attribute__((always_inline))
    CEventInteriorUseInfo(InteriorInfo_t* pInteriorInfo,
                          Interior_c* pInterior, int32 duration,
                          uint8 doInstantly)
        : m_pInteriorInfo(pInteriorInfo),
          m_pInterior(pInterior),
          m_duration(duration),
          m_doInstantly(doInstantly) {}
    ~CEventInteriorUseInfo() override; // D1/D2 0x44C380
                                        // (shared), D0 0x6437B8

    int32 GetEventType() const override;     // 0x6437DC, 81
    int32 GetEventPriority() const override; // 0x6437B0, 9
    int32 GetLifeTime() const override;      // 0x6437E4, 0
    // 0x6437EC. Through the parameter ctor, so accumulated
    // time / persistent reset instead of being copied
    // (quirk TERAMATI). A full event pool makes
    // CEvent::operator new return nullptr and the inlined
    // ctor then writes through it (quirk TERAMATI, same
    // pattern as the other events).
    CEvent* Clone() const override;
    // 0x643854. Always true, even for a null/dead ped
    // (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44AA44. With a ped: exactly ped->IsAlive(), the
    // event fields are ignored. Without: the CEvent base
    // rule inlined (persistent, or accumulated time <=
    // GetLifeTime() dispatched virtually).
    bool IsValid(CPed* ped) const override;
};

VALIDATE_SIZE(CEventInteriorUseInfo, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventInteriorUseInfo, m_pInteriorInfo, 0x10);
VALIDATE_OFFSET(CEventInteriorUseInfo, m_pInterior, 0x18);
VALIDATE_OFFSET(CEventInteriorUseInfo, m_duration, 0x20);
VALIDATE_OFFSET(CEventInteriorUseInfo, m_doInstantly, 0x24);
#pragma GCC diagnostic pop
