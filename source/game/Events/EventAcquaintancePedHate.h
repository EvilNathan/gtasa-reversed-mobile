#pragma once

#include "EventAcquaintancePed.h" // canonical base

// CEventAcquaintancePedHate — original Event/Events.h:1535
// (DWARF, byte_size 0x20), all bodies inline in the header.
// All 4 ledger symbols are reimplemented in
// EventAcquaintancePedHate.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// No members of its own: byte_size equals the base size
// (0x20) and CloneEditable allocates 0x20, calls only the
// base constructor and stores the vptr (TERAMATI). Everything
// else is inherited from CEventAcquaintancePed.
//
// Vtable _ZTV25CEventAcquaintancePedHate @ 0x82B758 (address
// point +0x10), 18 slots TERAMATI from relocations: 0
// CEventAcquaintancePed::~D1/D2 (0x44C2E0, folded, hence no
// D1/D2 ledger symbols), 1 ~D0 (own, 0x3C11D0), 2
// GetEventType (own, 36), 3 GetEventPriority (own, 26), 4
// CEventAcquaintancePed::GetLifeTime, 5
// CEventEditableResponse::Clone, 6
// CEventAcquaintancePed::AffectsPed, 7
// CEventAcquaintancePed::AffectsPedGroup, 8
// CEvent::IsCriminalEvent, 9 CEvent::ReportCriminalEvent, 10
// CEventEditableResponse::HasEditableResponse, 11
// CEventAcquaintancePed::GetSourceEntity, 12
// CEventAcquaintancePed::TakesPriorityOver, 13
// CEvent::GetLocalSoundLevel, 14
// CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid, 16
// CEventAcquaintancePed::CanBeInterruptedBySameEvent (true),
// 17 CloneEditable (own).
//
// The constructor is inline in the original (Events.h:1539,
// DWARF DW_INL_inlined at every call site, hence no C1/C2
// ledger symbols) and is kept inline here; it only forwards
// to the base, which registers a reference on a non-null
// acquaintance ped.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled vtable externals /
// hand construction in Core/Cheat.cpp, Peds/Ped.cpp,
// Peds/PedAcquaintanceScanner.cpp and
// Task/TaskComplexKillCriminal.cpp, the local shell class in
// Peds/Population.cpp (which also references a mis-mangled
// _ZTV27CEventAcquaintancePedHate), and the weak vtable stub
// in tests/collision_stubs.cpp must be dropped in favour of
// this header and the real constructor.

class CEventAcquaintancePedHate : public CEventAcquaintancePed {
public:
    // Inline, Events.h:1539. Param name INFERENSI (DWARF
    // leaves it unnamed).
    CEventAcquaintancePedHate(CPed* pAcquaintancePed)
        : CEventAcquaintancePed(pAcquaintancePed) {}
    // D0 0x3C11D0; D1/D2 folded with the base's at 0x44C2E0.
    ~CEventAcquaintancePedHate() override;

    int32 GetEventType() const override;     // 0x3C11F4, 36
    int32 GetEventPriority() const override; // 0x3C0428, 26
    // 0x3C11FC. Through the plain ctor, so the editable
    // fields (and accumulated time) reset instead of being
    // copied; Clone() copies the editable fields over
    // afterwards (quirk TERAMATI).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventAcquaintancePedHate, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventAcquaintancePedHate, m_pAcquaintancePed,
                0x18);
#pragma GCC diagnostic pop
