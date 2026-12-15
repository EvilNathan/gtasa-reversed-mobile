#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventAttractor — original Event/Events.h:1350 (DWARF,
// byte_size 0x30), bodies in Event/Events.cpp plus inline
// virtuals at 0x44DCB4..0x44DCEC. All 11 ledger
// CEventAttractor symbols are reimplemented in
// EventAttractor.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV15CEventAttractor @ 0x82DA30 (address point
// +0x10), 18 slots TERAMATI from relocations: the 17 CEvent
// slots plus slot 17 CloneEditable, with overrides at 0/1
// ~D1/D2/D0, 2 GetEventType, 3 GetEventPriority,
// 4 GetLifeTime, 6 AffectsPed and 17 CloneEditable; slots 5
// Clone and 10 HasEditableResponse are the
// CEventEditableResponse bodies, the rest (including
// GetSourceEntity, slot 11) inherited CEvent bodies.
// Declaration order below (via the bases) reproduces that
// slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - Peds/Population.cpp carries its own local CEventAttractor
//   declaration (derived from CEvent, not
//   CEventEditableResponse); replace it with an include of
//   this header.
// - Peds/PedAttractorManager.cpp calls IsEffectActive through
//   an asm-labelled external; drop it in favour of this
//   header.
// - Weak inert stubs for the ctor/dtor/IsEffectActive in
//   tests/collision_stubs.cpp, tests/test_population.cpp and
//   tests/test_ped_attractor_manager.cpp must be dropped once
//   this TU is linked in.

class C2dEffect;

class CEventAttractor : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:1376-1379);
    // public here so VALIDATE_OFFSET and host tests can name
    // them. Access does not affect ABI. m_forceUse is bool8
    // in DWARF (unsigned char, mangled 'h').
    C2dEffect* m_pEffect; // 0x18
    CEntity* m_pEntity;   // 0x20
    uint8 m_forceUse;     // 0x28
    // 0x29..0x2F tail padding

    // 0x447B10. Registers a reference on a non-null entity.
    CEventAttractor(C2dEffect* effect, CEntity* entity,
                    uint8 forceUse);
    ~CEventAttractor() override; // D1/D2 0x447B50, D0 0x447B78

    int32 GetEventType() const override;     // 0x44DCB4, 27
    int32 GetEventPriority() const override; // 0x44DCBC, 0
    int32 GetLifeTime() const override;      // 0x44DCC4, 0
    // 0x44DCCC. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x447C88. See EventAttractor.cpp for the full gate
    // chain; notable quirks TERAMATI: virtual GetEventType()
    // is called up to three times, and the final path queues
    // an IK look-at yet still returns false.
    bool AffectsPed(CPed* ped) const override;

    // Events.h:1366-1367, inline in the original (no ledger
    // symbol was emitted for either).
    C2dEffect* GetEffect() const { return m_pEffect; }
    CEntity* GetEntity() const { return m_pEntity; }

    // 0x447C00. Static. True iff the entity's model info
    // lists effect among its 2d effects and the effect type
    // byte (+0x0C) is 3. Neither pointer is null-checked
    // (quirk TERAMATI).
    static bool IsEffectActive(const CEntity* entity,
                               const C2dEffect* effect);
};

VALIDATE_SIZE(CEventAttractor, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventAttractor, m_pEffect, 0x18);
VALIDATE_OFFSET(CEventAttractor, m_pEntity, 0x20);
VALIDATE_OFFSET(CEventAttractor, m_forceUse, 0x28);
#pragma GCC diagnostic pop
