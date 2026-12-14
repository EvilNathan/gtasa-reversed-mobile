#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse
#include "../Core/Vector.h"

// CEventPotentialWalkIntoPed — original Event/Events.h:952
// (DWARF, byte_size 0x30, inherits CEventEditableResponse),
// bodies in Event/Events.cpp plus inline virtuals at
// 0x44D3B8..0x44D4C0. All 12 ledger
// CEventPotentialWalkIntoPed symbols are reimplemented in
// EventPotentialWalkIntoPed.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV26CEventPotentialWalkIntoPed @ 0x82D4C0 (address
// point +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 Clone (CEventEditableResponse), 6 AffectsPed, 7..10 base,
// 11 GetSourceEntity, 12 TakesPriorityOver, 13..16 base,
// 17 CloneEditable. The inline getters declared in the
// original header (GetOtherPed Events.h:969, GetTarget :970,
// GetMoveState :971) emit no ledger symbols and are not
// declared here; nothing in this TU needs them.

class CEventPotentialWalkIntoPed : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:979-981); public
    // here so VALIDATE_OFFSET can name them. Access does not
    // affect ABI. m_vTarget reuses the base tail padding at
    // 0x14 (base nvsize ends at 0x12).
    CVector m_vTarget;   // 0x14
    CPed* m_pOtherPed;   // 0x20
    int32 m_iMoveState;  // 0x28
    // 0x2C..0x2F tail padding

    // 0x446E5C. RegisterReference is called unconditionally,
    // even for a null ped (quirk TERAMATI; the destructor does
    // null-check before CleanUpOldReference).
    CEventPotentialWalkIntoPed(CPed* ped, const CVector& target,
                               int32 moveState);
    ~CEventPotentialWalkIntoPed() override; // D1/D2 0x446EA4,
                                            // D0 0x446ECC

    int32 GetEventType() const override;     // 0x44D3B8, 13
    int32 GetEventPriority() const override; // 0x44D3C0, 28
    int32 GetLifeTime() const override;      // 0x44D3C8, 0
    CEvent* CloneEditable() const override;  // 0x44D3D8
    bool AffectsPed(CPed* ped) const override; // 0x446F54
    CEntity* GetSourceEntity() const override; // 0x44D3D0
    bool TakesPriorityOver(const CEvent& other) const override;
    // 0x4470CC
};

VALIDATE_SIZE(CEventPotentialWalkIntoPed, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialWalkIntoPed, m_vTarget, 0x14);
VALIDATE_OFFSET(CEventPotentialWalkIntoPed, m_pOtherPed, 0x20);
VALIDATE_OFFSET(CEventPotentialWalkIntoPed, m_iMoveState, 0x28);
#pragma GCC diagnostic pop
