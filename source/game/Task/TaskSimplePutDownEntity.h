#pragma once

#include "../../core/Types.h"
#include "TaskSimpleHoldEntity.h" // CTaskSimpleHoldEntity base

// CTaskSimplePutDownEntity — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:473, size 0x60, public base
// CTaskSimpleHoldEntity at +0x00). All 11 ledger symbols
// reimplemented in TaskSimplePutDownEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...): 4 ctors (C1/C2 each), D0, Clone, GetTaskType.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 309 (0x135). The only own member is
// m_fTimeToDrop (float at +0x58, DWARF protected, flattened to
// public like the other Task headers): the anim-time threshold
// CTaskSimpleHoldEntity::SetPedPosition/ChoosePutDownHeight
// read/write at +0x58 for type 309. ProcessPed/MakeAbortable/
// SetPedPosition are inherited from CTaskSimpleHoldEntity
// (vtable relocations TERAMATI); there are no own overrides.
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
// - Default ctor: entity nullptr, offset (0,0,0), bone 6,
//   orientate 1, animId 0xBF, group 0, m_fTimeToDrop 0.6f;
//   m_fHeadingOffset (+0x28) and m_nAnimFlags (+0x34) are NOT
//   written (indeterminate until ProcessPed/StartAnim).
// - Ctor 1 likewise never writes m_fHeadingOffset/m_nAnimFlags
//   and forces m_bDontDropWhenAnimDone=false; ctor 2 never
//   writes m_fHeadingOffset; ctor 3 writes m_fHeadingOffset=0.
//   (All inherited from the corresponding HoldEntity ctor,
//   inlined in the original except ctor 2, which calls it.)
// - m_fTimeToDrop is written last in every ctor, after the
//   base ctor's RegisterReference/AddAnimBlockRef side effects.
// - Clone forces m_bDontDropWhenAnimDone=false on both paths
//   and copies m_fTimeToDrop; the non-hierarchy path leaves
//   m_fHeadingOffset/m_nAnimFlags unwritten in the clone.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleHoldEntity.h already provides CTask/CTaskSimple
//   (via TaskAttack.h), CVector and the CEntity/CAnimBlock/
//   CAnimBlendHierarchy forward declarations; nothing new is
//   forward-declared here.

class CTaskSimplePutDownEntity : public CTaskSimpleHoldEntity {
public:
    float m_fTimeToDrop; // 0x58
    uint8 m_pad5C[4];    // 0x5C

    // Parameter names INFERENSI from CTaskSimpleHoldEntity
    // (DWARF parameters are unnamed); timeToDrop is the float
    // stored to m_fTimeToDrop (TERAMATI).
    CTaskSimplePutDownEntity(CEntity* entity,
                             const CVector* offset,
                             uint8 boneId, uint8 orientateFlags,
                             AnimationId animId,
                             AssocGroupId animGroup,
                             float timeToDrop); // 0x65FC34
    // animName/blockName order as in HoldEntity ctor 2.
    CTaskSimplePutDownEntity(CEntity* entity,
                             const CVector* offset,
                             uint8 boneId, uint8 orientateFlags,
                             const char* animName,
                             const char* blockName,
                             int32 animFlags,
                             float timeToDrop); // 0x65FD14
    CTaskSimplePutDownEntity(CEntity* entity,
                             const CVector* offset,
                             uint8 boneId, uint8 orientateFlags,
                             CAnimBlock* animBlock,
                             CAnimBlendHierarchy* animHierarchy,
                             int32 animFlags,
                             float timeToDrop); // 0x65FD54
    CTaskSimplePutDownEntity(); // 0x65FE58

    // No destructor declared on purpose (see quirk above);
    // the implicit one is D0 0x662480 in the original.

    CTask* Clone() const override;      // 0x6624A4
    int32 GetTaskType() const override; // 0x66263C, returns 309

    // Declared in DWARF (TaskSecondary.h:495-496) with no
    // out-of-line symbol in the locked build; bodies INFERENSI
    // from the names/member, inlined here like the original.
    float GetTimeToDrop() { return m_fTimeToDrop; }
    void SetTimeToDrop(float timeToDrop) {
        m_fTimeToDrop = timeToDrop;
    }
};
VALIDATE_SIZE(CTaskSimplePutDownEntity, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePutDownEntity, m_fTimeToDrop, 0x58);
#pragma GCC diagnostic pop
