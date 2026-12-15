#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventPotentialWalkIntoObject — original Event/Events.h:921
// (DWARF, byte_size 0x28, inherits CEventEditableResponse),
// bodies in Event/Events.cpp plus inline virtuals at
// 0x44D2C4..0x44D3B8. All 11 ledger
// CEventPotentialWalkIntoObject symbols are reimplemented in
// EventPotentialWalkIntoObject.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV29CEventPotentialWalkIntoObject @ 0x82D420
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2, 1 ~D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 5 Clone (CEventEditableResponse), 6 AffectsPed,
// 7..10 base, 11 GetSourceEntity (base CEvent, NOT overridden
// here), 12 TakesPriorityOver, 13..16 base, 17 CloneEditable.
// The inline getters declared in the original header
// (GetObject Events.h:934, GetMoveState :935) emit no ledger
// symbols and are not declared here; nothing in this TU needs
// them.

class CObject;

class CEventPotentialWalkIntoObject
    : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:947-948); public
    // here so VALIDATE_OFFSET can name them. Access does not
    // affect ABI.
    CObject* m_pObject;  // 0x18
    int32 m_iMoveState;  // 0x20
    // 0x24..0x27 tail padding

    // 0x446C34. The object IS null-checked before
    // RegisterReference (TERAMATI).
    CEventPotentialWalkIntoObject(CObject* object,
                                  int32 moveState);
    ~CEventPotentialWalkIntoObject() override; // D1/D2 0x446C74,
                                               // D0 0x446C9C

    int32 GetEventType() const override;     // 0x44D2C4, 44
    int32 GetEventPriority() const override; // 0x44D2CC, 27
    int32 GetLifeTime() const override;      // 0x44D2D4, 0
    CEvent* CloneEditable() const override;  // 0x44D2DC
    bool AffectsPed(CPed* ped) const override; // 0x446D24
    // 0x446E54. Always returns true, whatever the other event
    // is (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventPotentialWalkIntoObject, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialWalkIntoObject, m_pObject, 0x18);
VALIDATE_OFFSET(CEventPotentialWalkIntoObject, m_iMoveState, 0x20);
#pragma GCC diagnostic pop
