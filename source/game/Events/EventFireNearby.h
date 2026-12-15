#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)
#include "../Core/Vector.h"        // canonical CVector

// CEventFireNearby — original Event/Events.h:3021 (DWARF,
// byte_size 0x20, inherits CEventEditableResponse), bodies in
// Event/Events.cpp plus inline virtuals at 0x44EBA0..0x44EC6C.
// All 11 ledger CEventFireNearby symbols are reimplemented in
// EventFireNearby.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV16CEventFireNearby @ 0x82E5C8 (address point
// +0x10), 18 slots TERAMATI from relocations: the 17 CEvent
// slots plus slot 17 CloneEditable, with overrides at 0/1
// ~D1/D2/D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 6 AffectsPed, 12 TakesPriorityOver and 17 CloneEditable;
// slots 5 Clone and 10 HasEditableResponse are the
// CEventEditableResponse bodies, the rest inherited CEvent
// bodies. Declaration order below (via the bases) reproduces
// that slot order.
//
// m_vFirePos sits at 0x14, inside the tail padding of the
// 0x18-byte base (DWARF data_member_location 0x14, TERAMATI):
// the base's last member ends at 0x12, so the 4-aligned CVector
// reuses 0x14..0x1F and the class stays 0x20 bytes.
//
// DWARF also declares a non-virtual GetFirePos() const
// (Events.h:3042, returning const CVector&) with no ledger
// symbol (inlined everywhere, INFERENSI); it is not declared
// here. No integration conflict found: no other TU carries an
// asm-labelled external or local stand-in for this class
// (TERAMATI by grep; CEventHandler only reads the inherited
// m_iTaskType at +0x0E for its response).

class CEventFireNearby : public CEventEditableResponse {
public:
    // DWARF Events.h:3046; public here so VALIDATE_OFFSET and
    // host tests can name it (original access BELUM TERBUKTI,
    // no DW_AT_accessibility on the member DIE). Access does
    // not affect ABI.
    CVector m_vFirePos; // 0x14

    // 0x44B464. Plain copy of the fire position; no other
    // state of its own.
    CEventFireNearby(const CVector& firePos);
    ~CEventFireNearby() override; // D1/D2 0x44C380 (shared empty
                                  // body), D0 0x44B498

    int32 GetEventType() const override;     // 0x44EBA0, 59
    int32 GetEventPriority() const override; // 0x44EBA8, 17
    int32 GetLifeTime() const override;      // 0x44EBB0, 0
    // 0x44EBB8. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x44B4E8. False while the ped already has an active task
    // of type 604 (CTaskComplexExtinguishFires, INFERENSI name
    // from that class's GetTaskType); otherwise exactly
    // ped->IsAlive(). The fire position and the ped's distance
    // to it are never consulted (quirk TERAMATI), and neither
    // ped nor its intelligence pointer is null-checked.
    bool AffectsPed(CPed* ped) const override;
    // 0x44B52C. Always true, whatever the other event is
    // (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventFireNearby, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventFireNearby, m_vFirePos, 0x14);
#pragma GCC diagnostic pop
