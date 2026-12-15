#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventPotentialWalkIntoVehicle — original Event/Events.h:892
// (DWARF, byte_size 0x28, inherits CEventEditableResponse),
// bodies in Event/Events.cpp plus inline virtuals at
// 0x44D1D0..0x44D2C0. All 11 ledger
// CEventPotentialWalkIntoVehicle symbols are reimplemented in
// EventPotentialWalkIntoVehicle.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Vtable _ZTV30CEventPotentialWalkIntoVehicle @ 0x82D380
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 ~D1/D2, 1 ~D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 5 Clone (CEventEditableResponse), 6 AffectsPed,
// 7..10 base, 11 GetSourceEntity (base CEvent, NOT overridden
// here), 12 TakesPriorityOver, 13..16 base, 17 CloneEditable.
// The inline getters declared in the original header
// (GetThreatVehicle Events.h:905, GetMoveState :906) emit no
// ledger symbols and are not declared here; nothing in this TU
// needs them.

class CVehicle;

class CEventPotentialWalkIntoVehicle
    : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:917-918); public
    // here so VALIDATE_OFFSET can name them. Access does not
    // affect ABI.
    CVehicle* m_pThreatVehicle; // 0x18
    int32 m_iMoveState;         // 0x20
    // 0x24..0x27 tail padding

    // 0x446964. Unlike CEventPotentialWalkIntoPed, the vehicle
    // IS null-checked before RegisterReference (TERAMATI).
    CEventPotentialWalkIntoVehicle(CVehicle* vehicle,
                                   int32 moveState);
    ~CEventPotentialWalkIntoVehicle() override; // D1/D2 0x4469A4,
                                                // D0 0x4469CC

    int32 GetEventType() const override;     // 0x44D1D0, 56
    int32 GetEventPriority() const override; // 0x44D1D8, 29
    int32 GetLifeTime() const override;      // 0x44D1E0, 0
    CEvent* CloneEditable() const override;  // 0x44D1E8
    bool AffectsPed(CPed* ped) const override; // 0x446A54
    // 0x446C2C. Always returns true, whatever the other event
    // is (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventPotentialWalkIntoVehicle, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialWalkIntoVehicle, m_pThreatVehicle,
                0x18);
VALIDATE_OFFSET(CEventPotentialWalkIntoVehicle, m_iMoveState, 0x20);
#pragma GCC diagnostic pop
