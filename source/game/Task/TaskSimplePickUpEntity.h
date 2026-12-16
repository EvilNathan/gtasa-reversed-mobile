#pragma once

#include "../../core/Types.h"
#include "TaskSimpleHoldEntity.h" // CTaskSimpleHoldEntity base;
                                 // CTask/CTaskSimple via
                                 // TaskAttack.h, CVector via
                                 // Core/Vector.h (both reused,
                                 // nothing redefined here)

// CTaskSimplePickUpEntity — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:445, size 0x68, public base
// CTaskSimpleHoldEntity at +0x00). All 9 ledger symbols
// reimplemented in TaskSimplePickUpEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...): 3 ctors (C1/C2 each), D0, Clone, GetTaskType.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 308 (0x134). Own members (DWARF,
// protected, flattened to public like the other Task headers):
// m_fTimeToAttach (float +0x58, anim-time threshold the base
// ProcessPed/SetPedPosition compare the anim time against for
// type 308) and m_vecTargetOffset (CVector +0x5C, local target
// offset the base ProcessPed transforms for type 308).
// ProcessPed/MakeAbortable/SetPedPosition are inherited from
// CTaskSimpleHoldEntity (vtable relocations TERAMATI); there
// are no own overrides besides Clone/GetTaskType.
//
// Quirks kept (TERAMATI):
// - No user-declared destructor in the original (DWARF
//   artificial): only a weak D0 exists, calling
//   CTaskSimpleHoldEntity D2 then CTask::operator delete, and
//   the vtable D1 slot points straight at
//   CTaskSimpleHoldEntity D2. Declaring no dtor here reproduces
//   that under clang (host g++ also emits weak D1/D2, an ABI
//   emission difference only).
// - Clone/GetTaskType are weak in the original (defined in the
//   header, INFERENSI); defined out-of-line here like
//   CTaskSimpleHoldEntity's, same symbol set.
// - Every ctor zeroes m_vecTargetOffset (no ctor takes it;
//   callers set it afterwards, e.g. via SetTargetOffset), and
//   Clone therefore does NOT copy it either: the clone's
//   target offset is (0,0,0) whatever the source held, while
//   m_fTimeToAttach is copied on both Clone paths.
// - Ctor 1 never writes m_fHeadingOffset/m_nAnimFlags and
//   forces m_bDontDropWhenAnimDone=false; ctor 2 never writes
//   m_fHeadingOffset; ctor 3 writes m_fHeadingOffset=0. (All
//   inherited from the corresponding HoldEntity ctor, inlined
//   in the original except ctor 2, which calls it.)
// - m_fTimeToAttach and the m_vecTargetOffset zeroing are
//   written last in every ctor, after the base ctor's
//   RegisterReference/AddAnimBlockRef side effects.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleHoldEntity.h already provides CTask/CTaskSimple
//   (via TaskAttack.h), CVector and the CEntity/CAnimBlock/
//   CAnimBlendHierarchy forward declarations; nothing new is
//   forward-declared here. TaskComplexGoPickUpEntity.cpp and
//   TaskSimpleHoldEntity.cpp still reach +0x58/+0x5C by raw
//   offset / weak vtable reference instead of this header.

class CTaskSimplePickUpEntity : public CTaskSimpleHoldEntity {
public:
    float m_fTimeToAttach;     // 0x58
    CVector m_vecTargetOffset; // 0x5C

    // Parameter names INFERENSI from CTaskSimpleHoldEntity
    // (DWARF parameters are unnamed); timeToAttach is the float
    // stored to m_fTimeToAttach (TERAMATI).
    CTaskSimplePickUpEntity(CEntity* entity,
                            const CVector* offset,
                            uint8 boneId, uint8 orientateFlags,
                            AnimationId animId,
                            AssocGroupId animGroup,
                            float timeToAttach); // 0x65F9F8
    // animName/blockName order as in HoldEntity ctor 2.
    CTaskSimplePickUpEntity(CEntity* entity,
                            const CVector* offset,
                            uint8 boneId, uint8 orientateFlags,
                            const char* animName,
                            const char* blockName,
                            int32 animFlags,
                            float timeToAttach); // 0x65FAE0
    CTaskSimplePickUpEntity(CEntity* entity,
                            const CVector* offset,
                            uint8 boneId, uint8 orientateFlags,
                            CAnimBlock* animBlock,
                            CAnimBlendHierarchy* animHierarchy,
                            int32 animFlags,
                            float timeToAttach); // 0x65FB28

    // No destructor declared on purpose (see quirk above);
    // the implicit one is D0 0x6622B4 in the original.

    CTask* Clone() const override;      // 0x6622D8
    int32 GetTaskType() const override; // 0x662478, returns 308

    // Declared in DWARF (TaskSecondary.h:465-467) with no
    // out-of-line symbol in the locked build; bodies INFERENSI
    // from the names/members, inlined here like the original.
    float GetTimeToAttach() { return m_fTimeToAttach; }
    CVector* GetTargetOffset() { return &m_vecTargetOffset; }
    void SetTargetOffset(CVector targetOffset) {
        m_vecTargetOffset = targetOffset;
    }
};
VALIDATE_SIZE(CTaskSimplePickUpEntity, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePickUpEntity, m_fTimeToAttach, 0x58);
VALIDATE_OFFSET(CTaskSimplePickUpEntity, m_vecTargetOffset, 0x5C);
#pragma GCC diagnostic pop
