#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse
#include "../Core/Vector.h"        // canonical CVector

// CEventPotentialWalkIntoFire — original Event/Events.h:2987
// (DWARF, byte_size 0x30, inherits CEventEditableResponse),
// bodies in Event/Events.cpp plus inline virtuals at
// 0x44EA94..0x44EB9C. All 10 ledger
// CEventPotentialWalkIntoFire symbols are reimplemented in
// EventPotentialWalkIntoFire.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV27CEventPotentialWalkIntoFire @ 0x82E528 (address
// point +0x10), 18 slots TERAMATI from relocations: overrides
// at 0/1 ~D1/D2/D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 6 AffectsPed and 17 CloneEditable; slot 5
// Clone and slot 10 HasEditableResponse are the
// CEventEditableResponse bodies, the rest (including slot 12
// TakesPriorityOver and slot 11 GetSourceEntity) inherited
// CEvent bodies. Declaration order below (via the bases)
// reproduces that slot order.
//
// m_vFirePos sits at 0x14, inside the tail padding of the
// 0x18-byte base (DWARF data_member_location 0x14, TERAMATI),
// as in CEventFireNearby.
//
// DWARF also declares non-virtual getters GetFirePos
// (Events.h:3006), GetStrength (:3007), GetFireRadius (:3008)
// and GetMoveState (:3009) with no ledger symbols (inlined
// everywhere, INFERENSI); they are not declared here. No
// integration conflict found: no other TU carries an
// asm-labelled external or local stand-in for this class
// (TERAMATI by grep; CEventHandler only dispatches on event
// type 46 to its own ComputePotentialWalkIntoFireResponse).

class CEventPotentialWalkIntoFire : public CEventEditableResponse {
public:
    // DWARF Events.h:3014-3017; public here so VALIDATE_OFFSET
    // and host tests can name them (original access BELUM
    // TERBUKTI, no DW_AT_accessibility on the member DIEs).
    // Access does not affect ABI.
    CVector m_vFirePos;  // 0x14
    float m_fStrength;   // 0x20
    float m_fFireRadius; // 0x24, derived from m_fStrength
    int32 m_iMoveState;  // 0x28
    // 0x2C..0x2F tail padding

    // 0x44B2EC. m_fFireRadius is bucketed from strength:
    // < 1.0f -> 1.05f, < 2.0f -> 1.35f, otherwise 1.85f;
    // a NaN strength fails both comparisons and lands on
    // 1.85f (quirk TERAMATI).
    CEventPotentialWalkIntoFire(const CVector& firePos,
                                float strength, int32 moveState);
    ~CEventPotentialWalkIntoFire() override; // D1/D2 0x44C380
                                             // (shared empty
                                             // body), D0 0x44B354

    int32 GetEventType() const override;     // 0x44EA94, 46
    int32 GetEventPriority() const override; // 0x44EA9C, 31
    int32 GetLifeTime() const override;      // 0x44EAA4, 0
    // 0x44EAAC. Plain re-construction from pos/strength/
    // moveState: editable-response fields reset and the fire
    // radius recomputed from strength (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x44B3A4. False unless the ped is alive, m_iMoveState
    // != 1, and its simplest active task is a go-to task whose
    // target segment (ped position -> task target) intersects
    // the fire sphere (centre m_vFirePos, radius
    // m_fFireRadius). No task at all also means false
    // (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventPotentialWalkIntoFire, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_vFirePos, 0x14);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_fStrength, 0x20);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_fFireRadius, 0x24);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_iMoveState, 0x28);
#pragma GCC diagnostic pop
