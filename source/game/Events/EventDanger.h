#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventDanger — original Event/Events.h:3379 (DWARF, byte_size
// 0x28), bodies in Event/Events.cpp plus inline virtuals at
// 0x44EF54..0x44F048. All 12 ledger CEventDanger symbols are
// reimplemented in EventDanger.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV12CEventDanger @ 0x82E8E0 (address point +0x10),
// 18 slots TERAMATI from relocations: the 17 CEvent slots plus
// slot 17 CloneEditable, with overrides at 0/1 ~D1/D2/D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 6 AffectsPed, 7 AffectsPedGroup, 11 GetSourceEntity and
// 17 CloneEditable; slots 5 Clone and 10 HasEditableResponse
// are the CEventEditableResponse bodies, the rest inherited
// CEvent bodies. Declaration order below (via the bases)
// reproduces that slot order.
//
// Integration conflict (dedupe when integrating, do not edit
// those files from here): Events/EventGunShot.h still carries
// its own CEventEditableResponse declaration, so a TU including
// both it and this header (which pulls the canonical
// EventEditableResponse.h) would see the class defined twice.

class CEventDanger : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:3405-3406);
    // public here so VALIDATE_OFFSET and host tests can name
    // them. Access does not affect ABI.
    CEntity* m_pDangerousEntity; // 0x18
    float m_dangerRadius;        // 0x20
    // 0x24..0x27 tail padding

    // 0x44C070. Registers a reference on a non-null entity.
    CEventDanger(CEntity* dangerousEntity, float dangerRadius);
    ~CEventDanger() override; // D1/D2 0x44C0D4, D0 0x44C0FC

    int32 GetEventType() const override;     // 0x44EF54, 75
    int32 GetEventPriority() const override; // 0x44EF5C, 20
    int32 GetLifeTime() const override;      // 0x44EF64, 0
    // 0x44EF6C. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x44C184. 2D (x/y only) distance to the dangerous entity
    // within m_dangerRadius, then CPed::IsAlive; a ped whose
    // vehicle (+0x708, INFERENSI m_pMyVehicle) is the dangerous
    // entity is never affected (quirks TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44C1FC. Calls GetSourceEntity() twice (quirk TERAMATI);
    // the source must be a ped (type byte +0x5A & 7 == 3,
    // INFERENSI), and the group leader's 2D distance is measured
    // to m_pDangerousEntity, not to the source entity (quirk
    // TERAMATI). No IsAlive check, unlike AffectsPed.
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44C2B8. A vehicle dangerous entity (type 2, INFERENSI)
    // resolves to its driver (+0x5A0, INFERENSI pDriver) when
    // it has one, else to itself.
    CEntity* GetSourceEntity() const override;
};

VALIDATE_SIZE(CEventDanger, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDanger, m_pDangerousEntity, 0x18);
VALIDATE_OFFSET(CEventDanger, m_dangerRadius, 0x20);
#pragma GCC diagnostic pop
