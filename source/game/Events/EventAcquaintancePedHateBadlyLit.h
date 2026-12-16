#pragma once

#include "EventAcquaintancePed.h" // canonical base
#include "../Core/Vector.h"       // canonical CVector

#include <cstddef>

// CEventAcquaintancePedHateBadlyLit — original
// Event/Events.h:1559 (DWARF, byte_size 0x30), AffectsPed in
// Event/Events.cpp, the rest inline in the header. All 6
// ledger symbols are reimplemented here / in
// EventAcquaintancePedHateBadlyLit.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV33CEventAcquaintancePedHateBadlyLit @ 0x832A80
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2 (folded with CEventAcquaintancePed's at 0x44C2E0,
// hence no D1/D2 ledger symbols), 1 ~D0 (0x5BF470), 2
// GetEventType (63), 3 GetEventPriority (25), 4
// CEventAcquaintancePed::GetLifeTime, 5
// CEventEditableResponse::Clone, 6 AffectsPed (own), 7
// CEventAcquaintancePed::AffectsPedGroup, 8
// CEvent::IsCriminalEvent, 9 CEvent::ReportCriminalEvent, 10
// CEventEditableResponse::HasEditableResponse, 11
// CEventAcquaintancePed::GetSourceEntity, 12
// CEventAcquaintancePed::TakesPriorityOver, 13
// CEvent::GetLocalSoundLevel, 14
// CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid, 16
// CanBeInterruptedBySameEvent (own, true), 17 CloneEditable.
//
// The constructor is inline in the original (Events.h:1563,
// DWARF DW_INL_inlined at both call sites, hence no C1/C2
// ledger symbols) and is kept inline here. A time-spotted of
// -1 means "stamp now": the ctor then overwrites both fields
// with CTimer::m_snTimeInMilliseconds and the acquaintance
// ped's position (matrix at ped+0x18, position at matrix+0x30,
// or ped+0x08 when there is no matrix; TERAMATI). A null
// acquaintance ped with -1 is dereferenced unchecked (quirk
// TERAMATI). Callers pass (-1, zero vector) to get the stamp
// (TERAMATI at the PedIntelligence.cpp:2077 call site).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Peds/PedAcquaintanceScanner.cpp
// carries a weak asm-labelled vtable external for this class
// and constructs it by hand (base ctor + vptr + field stores);
// replace with this header and the real constructor.

namespace event_acquaintance_ped_hate_badly_lit_detail {

// Asm-labelled external for the inline constructor below,
// original mangled name.
extern uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558

} // namespace event_acquaintance_ped_hate_badly_lit_detail

class CEventAcquaintancePedHateBadlyLit
    : public CEventAcquaintancePed {
public:
    // DWARF Events.h:1599-1600; public here so VALIDATE_OFFSET
    // and host tests can name them. Access does not affect ABI.
    int32 m_iTimeSpotted;               // 0x20
    CVector m_vTargetPosAtSpotTime;     // 0x24

    // Inline, Events.h:1563. Param names INFERENSI (DWARF
    // leaves them unnamed); the const on the last two params
    // is TERAMATI from DWARF. See the -1 stamping note above.
    CEventAcquaintancePedHateBadlyLit(CPed* pAcquaintancePed,
                                      const int32 iTimeSpotted,
                                      const CVector& vTargetPos)
        : CEventAcquaintancePed(pAcquaintancePed),
          m_iTimeSpotted(iTimeSpotted),
          m_vTargetPosAtSpotTime(vTargetPos) {
        if (m_iTimeSpotted == -1) {
            namespace detail =
                event_acquaintance_ped_hate_badly_lit_detail;
            m_iTimeSpotted =
                static_cast<int32>(detail::timerMs);
            const char* ped =
                reinterpret_cast<const char*>(pAcquaintancePed);
            const char* matrix =
                *reinterpret_cast<const char* const*>(ped + 0x18);
            const char* pos =
                matrix ? matrix + 0x30 : ped + 0x08;
            m_vTargetPosAtSpotTime =
                *reinterpret_cast<const CVector*>(pos);
        }
    }
    // D0 0x5BF470; D1/D2 folded with the base's at 0x44C2E0.
    ~CEventAcquaintancePedHateBadlyLit() override;

    int32 GetEventType() const override;     // 0x5BF494, 63
    int32 GetEventPriority() const override; // 0x5BF2E0, 25
    // 0x5BF4A4. Through the plain ctor, so the editable fields
    // reset instead of being copied (Clone() copies them over
    // afterwards), and a -1 time-spotted is re-stamped to now
    // with the acquaintance ped's current position (quirk
    // TERAMATI, via the ctor).
    CEvent* CloneEditable() const override;
    // 0x448398. Base acquaintance gates, then a same-source
    // badly-lit event already current on the ped suppresses
    // this one when it was spotted < 2000 ms later than the
    // current one OR < 1.0 units (squared) from its spot
    // position. See the .cpp for the exact gate order.
    bool AffectsPed(CPed* ped) const override;
    bool CanBeInterruptedBySameEvent() const override; // 0x5BF49C

    // Inline getters declared in the original header
    // (Events.h:1594-1595, DWARF); no ledger symbols.
    int32 GetTimeSpotted() const { return m_iTimeSpotted; }
    const CVector& GetTargetPosAtSpotTime() const {
        return m_vTargetPosAtSpotTime;
    }
};

VALIDATE_SIZE(CEventAcquaintancePedHateBadlyLit, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit,
                m_iTimeSpotted, 0x20);
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit,
                m_vTargetPosAtSpotTime, 0x24);
#pragma GCC diagnostic pop
