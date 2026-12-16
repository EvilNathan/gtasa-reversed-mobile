#pragma once

#include "../../core/Types.h"
#include "TaskComplexUsePairedAttractor.h" // CTaskComplex,
                                           // CScriptedEffectPair

// CTaskComplexUseAttractorPartner -- original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2396,
// size 0x28). All 10 ledger symbols reimplemented in
// TaskComplexUseAttractorPartner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 247. The acting half of a paired attractor:
// CreateFirstSubTask runs the pair's partner sequence as
// a CTaskComplexUseSequence (type 275) -- m_iPartnerTask1
// for the leader, m_iPartnerTask2 for the partner
// (TERAMATI from the field selection at +0x08/+0x18; note
// the crossed numbering vs CTaskComplexAttractorPartnerWait,
// where the leader takes m_iWaitingTask2, and vs the
// use-mode selection in CTaskComplexUsePairedAttractor,
// where the leader takes m_iPartnerUseMode2).
// CreateNextSubTask always returns nullptr and
// ControlSubTask returns m_pSubTask unchanged, so the
// parent (CTaskComplexUsePairedAttractor, type 246)
// decides what happens when the sequence ends.
//
// Quirks kept (TERAMATI): m_pCurrentPair is dereferenced
// unchecked in CreateFirstSubTask (a null pair crashes);
// the ped argument is unused there and in
// CreateNextSubTask/ControlSubTask; the padding bytes
// +0x19..+0x1F are never written by the ctor/Clone.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex and CScriptedEffectPair come from
//   TaskComplexUsePairedAttractor.h (which gets
//   CTaskComplex from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included
//   in the same TU).
// - TaskComplexUsePairedAttractor.cpp still inline-
//   constructs this class (alloc 0x28, weak extern vtable,
//   fields at +0x18/+0x20); point it at this header / the
//   real ctor at dedupe. Its comment already names this
//   class as type 247, matching GetTaskType here.

class CPed;

class CTaskComplexUseAttractorPartner : public CTaskComplex {
public:
    CTaskComplexUseAttractorPartner(
        bool isLeader,
        const CScriptedEffectPair* pair); // 0x5F61A0 (C1/C2)
    ~CTaskComplexUseAttractorPartner() override; // 0x5F61E8 / D0 0x5F61EC

    CTask* Clone() const override;      // 0x5FC750
    int32 GetTaskType() const override; // 0x5FC7A8, returns 247
    // Always nullptr; ped unused (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override; // 0x5F6210
    // new CTaskComplexUseSequence(leader ? pair->m_iPartnerTask1
    //                                     : pair->m_iPartnerTask2);
    // pair dereferenced unchecked, ped unused (TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F6218
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x5F62A0

public: // protected in the original (INFERENSI)
    bool m_bIsLeader; // 0x18
    uint8 m_pad19[7]; // 0x19, never written (TERAMATI)
    const CScriptedEffectPair* m_pCurrentPair; // 0x20
};
VALIDATE_SIZE(CTaskComplexUseAttractorPartner, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseAttractorPartner, m_bIsLeader,
                0x18);
VALIDATE_OFFSET(CTaskComplexUseAttractorPartner, m_pCurrentPair,
                0x20);
#pragma GCC diagnostic pop
