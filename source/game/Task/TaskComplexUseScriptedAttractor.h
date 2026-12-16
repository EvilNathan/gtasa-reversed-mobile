#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexUseScriptedAttractor -- original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2427,
// size 0x20). All 10 ledger symbols reimplemented in
// TaskComplexUseScriptedAttractor.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 249 (0xF9). CreateFirstSubTask looks the
// attractor's effect (m_pEffect, +0x08) up in
// CScripted2dEffects::ms_effects (64 entries, stride 0x40;
// CScripted2dEffects::GetIndex inlined, TERAMATI) and, on
// an exact hit, returns an inline-constructed
// CTaskComplexUseSequence whose m_id is
// ms_effectSequenceTaskIDs[index], bumping
// CTaskSequences::ms_taskSequence[m_id].m_iRefCount
// (stride 0x70, refcount +0x6C) with no m_id validity
// check. A miss (effect not exactly on a 0x40 slot within
// the first 64, including a null effect in practice)
// returns nullptr. CreateNextSubTask always returns
// nullptr; ControlSubTask returns m_pSubTask unchanged;
// the CPed* argument is unused by all three (TERAMATI).
//
// Quirks kept (TERAMATI): no null check on the attractor
// (its +0x08 is dereferenced unconditionally) or on the
// subtask allocation (fields are written through it); the
// index search is the original subtract-0x40 loop, so an
// effect pointer before ms_effects or between slots
// simply never matches; the refcount bump indexes
// ms_taskSequence with the raw task id, even -1.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CTaskSimple from
//   TaskAttack.h via it.
// - CPed/CPedAttractor are forward-declared only; the .cpp
//   reaches the attractor's m_pEffect by raw offset
//   (+0x08, name from Peds/PedAttractor.h) and the
//   scripted-effects/task-sequence globals via asm labels
//   with the original mangled names. The inline-
//   constructed subtask gets its vtable pointer from a
//   weak extern reference to the original vtable symbol,
//   so host tests link without stubbing it.
//   TaskComplexUseAttractor.cpp and
//   TaskComplexUsePairedAttractor.cpp already construct
//   this task inline through that same weak vtable
//   reference; point them at this header at dedupe.

class CPed;
class CPedAttractor;

class CTaskComplexUseScriptedAttractor : public CTaskComplex {
public:
    explicit CTaskComplexUseScriptedAttractor(
        const CPedAttractor* attractor); // 0x5F62A8 (C1/C2)
    ~CTaskComplexUseScriptedAttractor() override;
    // 0x5F62E0 / D0 0x5F62E4

    CTask* Clone() const override;      // 0x5FC7B0
    int32 GetTaskType() const override; // 0x5FC7F8, returns 249
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F6308
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F6310
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F63C0

public: // protected in the original (INFERENSI)
    // Member name INFERENSI from the sibling
    // CTaskComplexUsePairedAttractor (same offset); the
    // DWARF slice for this class carries no member name.
    // Constness TERAMATI from the ctor argument type.
    const CPedAttractor* m_pPedAttractor; // 0x18
};
VALIDATE_SIZE(CTaskComplexUseScriptedAttractor, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseScriptedAttractor,
                m_pPedAttractor, 0x18);
#pragma GCC diagnostic pop
