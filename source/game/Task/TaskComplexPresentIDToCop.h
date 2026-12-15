#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexPresentIDToCop — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:262, size 0x20). All 12
// ledger symbols reimplemented in
// TaskComplexPresentIDToCop.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 106. The ped presents ID to m_pHassleCop:
// CreateFirstSubTask builds a type-902 subtask
// (CTaskSimpleAchieveHeading, ctor TERAMATI) aimed from
// the cop's position toward the ped's; after a 902 the
// ped says event 69 and a type-413 subtask follows
// (inline CTaskSimpleHandsUp: CTaskSimpleRunTimedAnim
// base ctor, anim 142, blend 4.0/-4.0, 3000 ms, task
// type 413, name "HandsUp", then the HandsUp vtable
// overwrites the base one); after a 413 it asks
// CreateSubTask for type 1302, which CreateSubTask does
// not handle, so the task finishes (nullptr). Any other
// subtask type also finishes. ControlSubTask returns
// the subtask while m_pHassleCop is non-null and
// nullptr once the reference has been cleaned up; the
// ped argument is unused. No MakeAbortable/Serialize
// override (inherited, TERAMATI from the DWARF class
// DIE). GetHassleCop (DWARF :283) has no out-of-line
// symbol in the target (not in the ledger), so it is
// inline here; its body is INFERENSI (plain getter).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed is forward-declared only (via TaskAttack.h);
//   the .cpp reaches ped/cop fields by raw offset and
//   other externals via asm labels with the original
//   mangled names. The inline HandsUp subtask gets its
//   vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CTaskComplexPresentIDToCop : public CTaskComplex {
public:
    // Registers m_pHassleCop as a reference (even when
    // null; the call is unconditional, TERAMATI).
    CTaskComplexPresentIDToCop(CPed* hassleCop);
    // 0x6235C8 (C1/C2)
    ~CTaskComplexPresentIDToCop() override;
    // 0x623608 (D1/D2) / D0 0x623648

    CTask* Clone() const override;      // 0x624CF0
    int32 GetTaskType() const override; // 0x624D44, 106
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x623690
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x623800
    CTask* ControlSubTask(CPed* ped) override;     // 0x62388C

    CPed* GetHassleCop() const { return m_pHassleCop; }

public: // protected/private in the original (BELUM TERBUKTI)
    CPed* m_pHassleCop; // 0x18

    // Only 413 and 902 are built; anything else (incl.
    // the 1302 CreateNextSubTask asks for) is nullptr.
    CTask* CreateSubTask(int32 type,
                         const CPed* ped) const; // 0x623714
    float ComputeTargetHeading(
        const CPed& ped) const; // 0x6238A4
};
VALIDATE_SIZE(CTaskComplexPresentIDToCop, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPresentIDToCop, m_pHassleCop, 0x18);
#pragma GCC diagnostic pop
