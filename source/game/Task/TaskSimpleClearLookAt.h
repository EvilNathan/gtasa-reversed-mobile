#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask/CTaskSimple (canonical)

// CTaskSimpleClearLookAt — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2834, size 0x10, public
// CTaskSimple base, no members of its own). All 10 ledger
// symbols (8 distinct bodies; C1=C2, D1=D2) reimplemented in
// TaskSimpleClearLookAt.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// One-shot task (TERAMATI): ProcessPed asks
// g_ikChainMan.IsLooking(ped) and, only if true, calls
// g_ikChainMan.AbortLookAt(ped, 500); it always returns true
// (finished). Task type 270 (0x10E). Serialize writes only
// the task type id; there is no CreateTask static (Task.cpp
// case 270 allocates + default-constructs inline, TERAMATI
// in that file, not touched here).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task.cpp reaches this ctor through an asm-label external
//   (Ext_CTaskSimpleClearLookAt_CtorC1); replace with this
//   header at dedupe.
// - CPed/CEvent stay forward-declared (via TaskAttack.h);
//   externals are reached through asm labels in the .cpp.

class CTaskSimpleClearLookAt : public CTaskSimple {
public:
    // Only the CTaskSimple base ctor + vptr store (TERAMATI).
    // 0x5F8020 (C1/C2)
    CTaskSimpleClearLookAt();
    // Tail-jumps to CTaskSimple::~CTaskSimple (TERAMATI).
    // 0x5F8050 (D1/D2) / D0 0x5F8054 (+ CTask::operator delete)
    ~CTaskSimpleClearLookAt() override;

    CTask* Clone() const override;      // 0x5FCC4C
    int32 GetTaskType() const override; // 0x5FCC88, returns 270
    // Always returns true, ignores everything. 0x5F8078
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // AbortLookAt(ped, 500) iff IsLooking(ped); always true.
    // 0x5F8080
    bool ProcessPed(CPed* ped) override;
    void Serialize() override; // 0x5FCC90
};
VALIDATE_SIZE(CTaskSimpleClearLookAt, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; the only member is the inherited m_pParent.
VALIDATE_OFFSET(CTaskSimpleClearLookAt, m_pParent, 0x8);
#pragma GCC diagnostic pop
