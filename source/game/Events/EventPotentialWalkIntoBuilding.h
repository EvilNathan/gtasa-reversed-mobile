#pragma once

#include "EventBuildingCollision.h" // canonical base class

// CEventPotentialWalkIntoBuilding — original Event/Events.h:2138
// (DWARF, byte_size 0x38, inherits CEventBuildingCollision
// publicly, no members of its own). Exactly 1 ledger symbol
// exists for this class, AffectsPed at 0x44A51C, reimplemented
// in EventPotentialWalkIntoBuilding.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// The DWARF declaration also lists a ctor (Events.h:2141,
// const CBuilding*, const CVector&, const CVector&, const int),
// a virtual dtor (:2149, vtable slot 0), GetEventType (:2151,
// slot 2), GetEventPriority (:2152, slot 3) and Clone (:2153,
// slot 5) — but none of them has a symbol in the locked build,
// and there is no vtable/typeinfo symbol for this class and no
// relocation anywhere referencing AffectsPed either (TERAMATI).
// Why the rest was stripped while AffectsPed survived is BELUM
// TERBUKTI (dead class, INFERENSI). They are declared here to
// match the DWARF vtable layout but deliberately NOT defined:
// defining them would invent symbols the original does not
// have. GetLifeTime (slot 4) is not redeclared in the DWARF, so
// the CEventBuildingCollision one is inherited. Because the
// first non-inline virtual declared here is the dtor, this TU
// emits no vtable, matching the original (TERAMATI).
//
// Layout is entirely the base's: m_iPieceType 0x0E,
// m_iMoveState 0x10, m_fImpulseMagnitude 0x14, m_pBuilding
// 0x18, m_vNormal 0x20, m_vPos 0x2C (see
// EventBuildingCollision.h). AffectsPed reads only m_iMoveState
// (as uint16, quirk TERAMATI) and m_pBuilding.

class CEventPotentialWalkIntoBuilding
    : public CEventBuildingCollision {
public:
    // Declared in DWARF (Events.h:2141) but no symbol in the
    // locked build; not defined here (see above). Param names
    // INFERENSI from the base ctor they would feed.
    CEventPotentialWalkIntoBuilding(const CBuilding* building,
                                    const CVector& normal,
                                    const CVector& pos,
                                    const int32 moveState);
    ~CEventPotentialWalkIntoBuilding() override; // slot 0, no symbol

    int32 GetEventType() const override;     // slot 2, no symbol
    int32 GetEventPriority() const override; // slot 3, no symbol
    CEvent* Clone() const override;          // slot 5, no symbol
    // 0x44A51C, slot 6. The only ledger symbol of this class.
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventPotentialWalkIntoBuilding, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPotentialWalkIntoBuilding, m_iMoveState, 0x10);
VALIDATE_OFFSET(CEventPotentialWalkIntoBuilding, m_pBuilding, 0x18);
#pragma GCC diagnostic pop
