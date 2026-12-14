#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexUsePairedAttractor -- original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2322,
// size 0x40). All 14 ledger symbols reimplemented in
// TaskComplexUsePairedAttractor.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 246. Subtask types handled/created here: 247
// CTaskComplexUseAttractorPartner, 248
// CTaskComplexAttractorPartnerWait, 249
// CTaskComplexUseScriptedAttractor and 1302 (no task:
// BroadcastDeparture, nullptr). The three subtask classes
// are only inline-constructed here (alloc 0x28/0x28/0x20,
// CTaskComplex base ctor, weak extern vtable, then their
// DWARF fields at +0x18/+0x20); their own ledger rows are
// not part of this class.
//
// Quirks kept (TERAMATI): SeekPartnership scans pair slots
// (m_iPartnerProgress + 4..7) % 4 and does not break after
// a match (later slots are still probed, they just fail
// the already-has-partner check); it only checks
// m_iNoOfPairs >= 1, never the per-slot bound.
// CreateNextSubTask on a 247 subtask dereferences
// m_pCurrentEffectPair unchecked and only advances
// m_iPartnerProgress for the leader; on a 249 subtask it
// increments m_iSoloProgress unconditionally (the value
// is otherwise never read in this class). Clone copies
// only the attractor: partnership/progress reset.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CScriptedEffectPair/CScriptedEffectPairs have no
//   header of their own yet; DWARF layouts below. The
//   CScripted2dEffects statics/methods and the
//   CPedAttractorManager calls are reached via asm labels
//   in the .cpp; CPed/CPedAttractor are forward-declared
//   only and their fields are reached by raw offset
//   (attractor m_pEffect +0x08, ped intelligence +0x538
//   with its task manager at +0x08).

class CPed;
class CPedAttractor;

// CScriptedEffectPair (DWARF size 0x24). Side 1 is the
// non-leader, side 2 the leader in this class (TERAMATI
// from the use-mode field selection in CreateNextSubTask).
class CScriptedEffectPair {
public:
    int32 m_iEffect1;            // 0x00
    int32 m_iWaitingTask1;       // 0x04
    int32 m_iPartnerTask1;       // 0x08
    int32 m_iPartnerUseMode1;    // 0x0C
    int32 m_iEffect2;            // 0x10
    int32 m_iWaitingTask2;       // 0x14
    int32 m_iPartnerTask2;       // 0x18
    int32 m_iPartnerUseMode2;    // 0x1C
    bool m_bUsePartnerImmediately; // 0x20
    uint8 m_pad21[3];            // 0x21
};
VALIDATE_SIZE(CScriptedEffectPair, 0x24);
VALIDATE_OFFSET(CScriptedEffectPair, m_iEffect1, 0x0);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerUseMode1, 0xC);
VALIDATE_OFFSET(CScriptedEffectPair, m_iEffect2, 0x10);
VALIDATE_OFFSET(CScriptedEffectPair, m_iPartnerUseMode2, 0x1C);
VALIDATE_OFFSET(CScriptedEffectPair, m_bUsePartnerImmediately,
                0x20);

// CScriptedEffectPairs (DWARF size 0x94).
class CScriptedEffectPairs {
public:
    int32 m_iNoOfPairs;              // 0x00
    CScriptedEffectPair m_pairs[4];  // 0x04
};
VALIDATE_SIZE(CScriptedEffectPairs, 0x94);
VALIDATE_OFFSET(CScriptedEffectPairs, m_iNoOfPairs, 0x0);
VALIDATE_OFFSET(CScriptedEffectPairs, m_pairs, 0x4);

class CTaskComplexUsePairedAttractor : public CTaskComplex {
public:
    // 0x75F0D8, value 10000 (TERAMATI); not read by any
    // function of this class in the locked build.
    static const int32 ms_iUseAttractorAloneTime;

    explicit CTaskComplexUsePairedAttractor(
        CPedAttractor* attractor); // 0x5F5948 (C1/C2)
    ~CTaskComplexUsePairedAttractor() override; // 0x5F5988 / D0 0x5F598C

    CTask* Clone() const override;      // 0x5FC698
    int32 GetTaskType() const override; // 0x5FC6E8, returns 246
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F5B7C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F5ED4
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F5F3C

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5F5D8C
    void SeekPartnership(CPed* ped);             // 0x5F59B0
    void SetPartnership(CPed* partner, bool isLeader,
                        const CScriptedEffectPair* pair); // 0x5F5AFC
    void ClearPartnership(); // 0x5F5B40

public: // protected in the original (DWARF)
    CPedAttractor* m_pPedAttractor; // 0x18
    CPed* m_pPartnerPed;            // 0x20
    bool m_bIsLeader;               // 0x28
    uint8 m_pad29[7];               // 0x29
    const CScriptedEffectPair* m_pCurrentEffectPair; // 0x30
    int32 m_iPartnerProgress; // 0x38
    int32 m_iSoloProgress;    // 0x3C
};
VALIDATE_SIZE(CTaskComplexUsePairedAttractor, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor, m_pPedAttractor,
                0x18);
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor, m_pPartnerPed,
                0x20);
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor, m_bIsLeader, 0x28);
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor,
                m_pCurrentEffectPair, 0x30);
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor, m_iPartnerProgress,
                0x38);
VALIDATE_OFFSET(CTaskComplexUsePairedAttractor, m_iSoloProgress,
                0x3C);
#pragma GCC diagnostic pop
