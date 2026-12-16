#pragma once

#include "../../core/Types.h"
#include "TaskSimplePlayHandSignalAnim.h" // CTaskSimpleAnim base

// CTaskSimpleRunAnim — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:137, size 0x30). All 9 ledger
// symbols (C1/C2 share one body per ctor; 7 unique bodies)
// reimplemented in TaskSimpleRunAnim.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Default task type 400 (0x190); the long ctor takes a custom
// task type (stored truncated to uint16) and a name pointer
// that is never read (TERAMATI quirk — callers pass e.g.
// "Cower" and overwrite the vtable afterwards for the inline
// subclasses). Clone() goes through the short ctor, so a
// custom task type resets to 400 (quirk). ProcessPed does not
// call StartAnim; it inlines the same blend + finish-callback
// sequence after checking no association for m_animID exists
// yet on the ped clump (TERAMATI). The destructor is implicit
// in the original (DWARF artificial, vtable D1 slot =
// CTaskSimpleAnim's D2, only the deleting D0 exists as a
// symbol), so none is declared here either — declaring one
// would change that.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleAnim comes from TaskSimplePlayHandSignalAnim.h
//   (its minimal DWARF layout + inline ctor/dtor live there);
//   CTask/CTaskSimple/AssocGroupId/AnimationId from
//   TaskAttack.h via it. CPed/CEvent/CAnimBlendAssociation
//   are forward-declared only; the .cpp reaches the ped clump
//   by raw offset (noted there) and other externals via asm
//   labels with the original mangled names.
// - Many Task/TaskComplex*.cpp, Events/EventHandler.cpp and
//   Task/Task.cpp still construct this task through
//   asm-labelled ctor stand-ins (often overwriting the vtable
//   for inline subclasses); point them at this header when
//   integrating. tests/collision_stubs.cpp has weak inert
//   stubs for both ctors; the real definitions here are
//   strong and win at link time.

class CTaskSimpleRunAnim : public CTaskSimpleAnim {
public:
    // Parameter names from DWARF (TERAMATI). Task type fixed
    // at 400; bHoldLastFrame lands in flag bit2, bits 3..7
    // keep whatever the allocation contained (quirk).
    CTaskSimpleRunAnim(AssocGroupId animGroup,
                       AnimationId animID, float fBlendDelta,
                       bool bHoldLastFrame); // 0x5D776C
    // pTaskName is ignored entirely and iTaskType is
    // truncated to uint16 (TERAMATI).
    CTaskSimpleRunAnim(AssocGroupId animGroup,
                       AnimationId animID, float fBlendDelta,
                       int32 iTaskType, const char* pTaskName,
                       bool bHoldLastFrame); // 0x5D77E0
    // No destructor declared: implicit, see header comment.
    // D0 0x5D9154, D1 slot inherited from CTaskSimpleAnim.

    CTask* Clone() const override;      // 0x5D91E4, type -> 400
    int32 GetTaskType() const override; // 0x424D0C, m_iTaskType
    bool ProcessPed(CPed* ped) override; // 0x5D785C
    // MakeAbortable (slot 7) and Serialize (slot 8) are
    // inherited from CTaskSimpleAnim / CTask (TERAMATI
    // vtable); this class overrides neither.

    // Protected in the original (DWARF); public here like the
    // other reversed task headers so host tests can drive it.
    // Blends the anim and arms the finish callback; does not
    // null-check the blend result (TERAMATI quirk).
    void StartAnim(CPed* ped); // 0x5D78D0

public: // protected in the original (DWARF)
    AssocGroupId m_animGroup; // 0x1C (reuses base tail padding)
    AnimationId m_animID;     // 0x20
    float m_fBlendDelta;      // 0x24
    uint16 m_iTaskType;       // 0x28
    uint8 m_pad2A[6];         // 0x2A
};
VALIDATE_SIZE(CTaskSimpleRunAnim, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
