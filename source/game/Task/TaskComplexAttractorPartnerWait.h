#pragma once

#include "../../core/Types.h"
#include "TaskComplexUsePairedAttractor.h" // CTaskComplex,
                                           // CScriptedEffectPair

// CTaskComplexAttractorPartnerWait -- original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2365,
// size 0x28). All 10 ledger symbols reimplemented in
// TaskComplexAttractorPartnerWait.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 248. The waiting half of a paired attractor:
// CreateFirstSubTask runs the pair's waiting sequence as a
// CTaskComplexUseSequence (type 275) -- m_iWaitingTask2 for
// the leader, m_iWaitingTask1 for the partner (TERAMATI
// from the field selection). CreateNextSubTask always
// returns nullptr and ControlSubTask returns m_pSubTask
// unchanged, so the parent (CTaskComplexUsePairedAttractor,
// type 246) decides when the wait ends.
//
// Quirks kept (TERAMATI): m_pCurrentPair is dereferenced
// unchecked in CreateFirstSubTask (a null pair crashes);
// the ped argument is unused there and in
// CreateNextSubTask/ControlSubTask; the padding bytes
// +0x19..+0x1F are never written by the ctor/Clone.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex and CScriptedEffectPair come from
//   TaskComplexUsePairedAttractor.h (which gets CTaskComplex
//   from TaskComplexFollowNodeRoute.h; the identical copy
//   in TaskManager.h must not be included in the same TU).
// - TaskComplexUsePairedAttractor.cpp still inline-
//   constructs this class (alloc 0x28, weak extern vtable,
//   fields at +0x18/+0x20); point it at this header / the
//   real ctor at dedupe. Its comment already names this
//   class as type 248, matching GetTaskType here.

class CPed;

class CTaskComplexAttractorPartnerWait : public CTaskComplex {
public:
    CTaskComplexAttractorPartnerWait(
        bool isLeader,
        const CScriptedEffectPair* pair); // 0x5F6098 (C1/C2)
    ~CTaskComplexAttractorPartnerWait() override; // 0x5F60E0 / D0 0x5F60E4

    CTask* Clone() const override;      // 0x5FC6F0
    int32 GetTaskType() const override; // 0x5FC748, returns 248
    // Always nullptr; ped unused (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override; // 0x5F6108
    // new CTaskComplexUseSequence(leader ? pair->m_iWaitingTask2
    //                                     : pair->m_iWaitingTask1);
    // pair dereferenced unchecked, ped unused (TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F6110
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x5F6198

public: // protected in the original (INFERENSI)
    bool m_bIsLeader; // 0x18
    uint8 m_pad19[7]; // 0x19, never written (TERAMATI)
    const CScriptedEffectPair* m_pCurrentPair; // 0x20
};
VALIDATE_SIZE(CTaskComplexAttractorPartnerWait, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexAttractorPartnerWait, m_bIsLeader,
                0x18);
VALIDATE_OFFSET(CTaskComplexAttractorPartnerWait, m_pCurrentPair,
                0x20);
#pragma GCC diagnostic pop
