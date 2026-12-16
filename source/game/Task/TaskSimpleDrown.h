#pragma once

#include "../../core/Types.h"
#include "TaskSimpleDie.h" // CTaskSimpleDie base (CTask/
                           // CTaskSimple via TaskAttack.h)

// CTaskSimpleDrown — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:516, size 0x40). All 9 ledger rows
// (7 unique addresses) reimplemented in TaskSimpleDrown.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// The class derives from CTaskSimpleDie (TERAMATI: DWARF
// inheritance, D1/D2 folded onto CTaskSimpleDie's at
// 0x5EFEAC, vtable MakeAbortable slot still points at
// CTaskSimpleDie::MakeAbortable) and adds one member,
// m_bFirstTime (bool, 0x38, DWARF). It overrides Clone,
// GetTaskType (213, 0xD5), Serialize (task type only) and
// ProcessPed. Vtable _ZTV16CTaskSimpleDrown @ 0x8346E0,
// address point +0x10, slots TERAMATI from relocations:
// CTaskSimpleDie D2, D0, Clone, CTaskSimple::GetSubTask,
// CTaskSimple::IsSimpleTask, GetTaskType, CTask::StopTimer,
// CTaskSimpleDie::MakeAbortable, Serialize, ProcessPed,
// CTaskSimple::SetPedPosition.
//
// The ctor is CTaskSimpleDie(group 0, anim 140, blendDelta
// 4.0f, animSpeed 0.0f) with m_bFirstTime=true; the base
// ctor is inlined in the original (TERAMATI field stores:
// hierarchy null, flags 0, 0x2C byte &= 0xFC, m_pAnim null).
// Anim 140's name is BELUM TERBUKTI (CTaskSimpleDie::
// ProcessPed sends CEventDeath(m_animID == 140), so the id
// is the drowning death anim, INFERENSI).
//
// ProcessPed (TERAMATI): on the first call only
// (m_bFirstTime), SetPedState(54), clear bit 9 (0x200) of
// the ped flag qword at +0x584 (bit name BELUM TERBUKTI),
// and if FindPlayerPed(-1) == ped, CStats::IncrementStat
// (170, 1.0f); m_bFirstTime is then cleared. Every call
// delegates to CTaskSimpleDie::ProcessPed and discards its
// result, always returning false.
//
// Quirks kept (TERAMATI): Clone is a fresh task —
// m_bFirstTime resets to true and group/anim/blend/speed/
// parent/anim restart at ctor defaults even if the source
// had been processed or mutated; Serialize saves only the
// task type, never m_bFirstTime; the ctor clears only bits
// 0-1 of the 0x2C byte and leaves padding 0x39..0x3F
// untouched (fresh-allocation bytes survive).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base is CTaskSimpleDie from TaskSimpleDie.h, which
//   brings CTask/CTaskSimple from TaskAttack.h; including
//   TaskManager.h (duplicate CTaskComplex) in the same TU
//   as TaskComplexFollowNodeRoute.h stays forbidden, this
//   header includes neither.
// - TaskComplexDie.cpp still constructs this task inline by
//   raw offset (CTaskSimple ctor + vtable store + field
//   stores) and Task.cpp's CreateTask calls the ctor via an
//   asm-label extern; both can switch to this header at
//   dedupe. tests/collision_stubs.cpp has a weak-inert
//   CTaskSimpleDrown C1 entry to drop then.
// - DWARF declares a static CreateTask (TaskBasic.h:536)
//   but no standalone symbol exists in the ledger/nm
//   (BELUM TERBUKTI whether it was inlined at call sites),
//   so it is not declared here.

class CTaskSimpleDrown : public CTaskSimpleDie {
public:
    bool m_bFirstTime; // 0x38
    uint8 m_pad39[7];  // 0x39

    CTaskSimpleDrown(); // 0x5F0800
    ~CTaskSimpleDrown() override; // D1/D2 0x5EFEAC (folded
                                  // onto CTaskSimpleDie),
                                  // D0 0x5F085C

    CTask* Clone() const override;      // 0x5FAB30, fresh task
    int32 GetTaskType() const override; // 0x5FAB98, returns 213
    bool ProcessPed(CPed* ped) override; // 0x5F08AC, always false
    void Serialize() override;           // 0x5FABA0, type only
};
VALIDATE_SIZE(CTaskSimpleDrown, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDrown, m_animGroup, 0x10);
VALIDATE_OFFSET(CTaskSimpleDrown, m_animID, 0x14);
VALIDATE_OFFSET(CTaskSimpleDrown, m_pAnimHierarchy, 0x18);
VALIDATE_OFFSET(CTaskSimpleDrown, m_flags, 0x20);
VALIDATE_OFFSET(CTaskSimpleDrown, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleDrown, m_fAnimSpeed, 0x28);
VALIDATE_OFFSET(CTaskSimpleDrown, m_pAnim, 0x30);
VALIDATE_OFFSET(CTaskSimpleDrown, m_bFirstTime, 0x38);
#pragma GCC diagnostic pop
