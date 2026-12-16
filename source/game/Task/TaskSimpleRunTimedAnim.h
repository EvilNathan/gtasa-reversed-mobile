#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer (+ CTaskComplex)
#include "TaskSimplePlayHandSignalAnim.h" // CTaskSimpleAnim base

// CTaskSimpleRunTimedAnim — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:248, size 0x40). All 10 ledger
// symbols (8 unique bodies; C1/C2 alias per ctor) reimplemented
// in TaskSimpleRunTimedAnim.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Default task type 402 (0x192); the long ctor takes a custom
// task type (stored truncated to uint16) and a name pointer that
// is never read (TERAMATI quirk — callers pass e.g. "HandsUp"/
// "LookAbout" and overwrite the vtable afterwards for the
// inline subclasses). Clone() goes through the short ctor, so a
// custom task type resets to 402 (quirk). m_fBlendOutDelta is
// stored/cloned/serialized but never read by ProcessPed or
// StartAnim in this class (TERAMATI). StartAnim does NOT arm
// m_timer; only the inline start inside ProcessPed does
// (TERAMATI asymmetry). The destructor is implicit in the
// original (DWARF artificial, vtable D1 slot = CTaskSimpleAnim's
// D2, only the deleting D0 exists as a symbol), so none is
// declared here either — declaring one would change that.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleAnim comes from TaskSimplePlayHandSignalAnim.h
//   (its minimal DWARF layout + inline ctor/dtor live there);
//   CTaskTimer from TaskComplexFollowNodeRoute.h; CTask/
//   CTaskSimple/AssocGroupId/AnimationId from TaskAttack.h via
//   both. CPed/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
// - Events/EventHandler.cpp, Task/TaskComplexSunbathe.cpp and
//   Task/TaskComplexWalkRoundBuildingAttempt.cpp still construct
//   this task through asm-labelled ctor stand-ins; point them at
//   this header when integrating. tests/collision_stubs.cpp has
//   a weak inert stub for the long ctor (stub_evh_87); the real
//   definition here is strong and wins at link time.

class CTaskSimpleRunTimedAnim : public CTaskSimpleAnim {
public:
    // Parameter names animGroup/animID/fBlendDelta/
    // fBlendOutDelta/iDuration/bHoldLastFrame from DWARF
    // (TERAMATI). Task type fixed at 402.
    CTaskSimpleRunTimedAnim(AssocGroupId animGroup,
                            AnimationId animID, float fBlendDelta,
                            float fBlendOutDelta, int32 iDuration,
                            bool bHoldLastFrame); // 0x5D7E38
    // iTaskType/taskName names INFERENSI (no DWARF names for this
    // ctor's parameters); taskName is ignored entirely and
    // iTaskType is truncated to uint16 (TERAMATI).
    CTaskSimpleRunTimedAnim(AssocGroupId animGroup,
                            AnimationId animID, float fBlendDelta,
                            float fBlendOutDelta, int32 iDuration,
                            int32 iTaskType, const char* taskName,
                            bool bHoldLastFrame); // 0x5D7EC8
    // No destructor declared: implicit, see header comment.
    // D0 0x5D9260, D1 slot inherited from CTaskSimpleAnim.

    CTask* Clone() const override;      // 0x5D92F0, type -> 402
    int32 GetTaskType() const override; // 0x424E4C, m_iTaskType
    bool ProcessPed(CPed* ped) override; // 0x5D7F58
    void Serialize() override;           // 0x5D9384
    // MakeAbortable is inherited from CTaskSimpleAnim
    // (vtable slot 7, TERAMATI).

    // DWARF decl Task/TaskAnims.h:281, but no out-of-line symbol
    // in the target and not in the ledger (only inlined instances
    // may exist); declared only, body BELUM TERBUKTI.
    static CTask* CreateTask();

    // Protected in the original (DWARF); public here like the
    // other reversed task headers so host tests can drive it.
    // Blends the anim and arms the delete callback; does not
    // touch m_timer and does not null-check the blend result
    // (TERAMATI quirks).
    void StartAnim(CPed* ped); // 0x5D8050

public: // protected in the original (DWARF)
    AssocGroupId m_animGroup; // 0x1C (reuses base tail padding)
    AnimationId m_animID;     // 0x20
    float m_fBlendDelta;      // 0x24
    float m_fBlendOutDelta;   // 0x28
    int32 m_iDuration;        // 0x2C
    CTaskTimer m_timer;       // 0x30
    uint16 m_iTaskType;       // 0x3C
    uint8 m_pad3E[2];         // 0x3E
};
VALIDATE_SIZE(CTaskSimpleRunTimedAnim, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_fBlendOutDelta, 0x28);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_iDuration, 0x2C);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_timer, 0x30);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_iTaskType, 0x3C);
#pragma GCC diagnostic pop
