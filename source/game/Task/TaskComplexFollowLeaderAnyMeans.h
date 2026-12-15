#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexFollowLeaderAnyMeans — original in
// Task/TaskSeekEntity.cpp (DWARF decl Task/TaskSeekEntity.h:1091,
// size 0x38). All 11 ledger symbols reimplemented in
// TaskComplexFollowLeaderAnyMeans.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 923 (0x39B). Subtask types handled/created: 203
// stand still (2000), 719 car drive timed, 913 follow leader in
// formation, 922 seek entity any means (inline-constructed,
// XY-offset calculator), 1302 (next after 913; CreateSubTask
// maps it to nullptr).
//
// Quirks kept (TERAMATI): m_bUseAnyMeans is never written by
// the ctor or Clone (left as whatever the allocation held; who
// sets it, if anyone, is BELUM TERBUKTI); CreateFirstSubTask
// ignores the ped and always builds the 913 formation task;
// ControlSubTask ignores the ped too and dereferences
// m_pSubTask with no null check once the leader is non-null;
// CreateNextSubTask dereferences m_pSubTask, and m_pLeader /
// the ped for the in-vehicle flag, with no null checks; the
// inline 922 seek task is allocated with operator new(0x50)
// yet written up to +0x68 (the CTask pool allocator ignores
// the size, INFERENSI; its own Clone does the same).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - CPed/CPedGroup are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   Inline-constructed objects (913 formation, 922 seek any
//   means + its XY-offset calculator, 719 car drive timed) get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CPedGroup;

class CTaskComplexFollowLeaderAnyMeans : public CTaskComplex {
public:
    // The leader is registered as a reference when non-null.
    // m_bUseAnyMeans is NOT initialised (quirk, TERAMATI).
    CTaskComplexFollowLeaderAnyMeans(CPedGroup* pedGroup,
                                     CPed* leader,
                                     const CVector& offset);
    // 0x6635B4 (C1/C2)
    ~CTaskComplexFollowLeaderAnyMeans() override;
    // 0x66362C / D0 0x66366C

    CTask* Clone() const override;      // 0x664A20
    int32 GetTaskType() const override; // 0x664A94, returns 923
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6636B4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6638EC
    CTask* ControlSubTask(CPed* ped) override;     // 0x66396C

public: // protected in the original (DWARF)
    CTask* CreateSubTask(int32 type, const CPed* ped) const;
    // 0x663758

    CPedGroup* m_pPedGroup; // 0x18
    CPed* m_pLeader;        // 0x20 (registered reference)
    CVector m_vOffset;      // 0x28
    bool m_bUseAnyMeans;    // 0x34, never written here (quirk)
    uint8 m_pad35[3];       // 0x35, untouched by ctors
};
VALIDATE_SIZE(CTaskComplexFollowLeaderAnyMeans, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowLeaderAnyMeans, m_pPedGroup,
                0x18);
VALIDATE_OFFSET(CTaskComplexFollowLeaderAnyMeans, m_pLeader, 0x20);
VALIDATE_OFFSET(CTaskComplexFollowLeaderAnyMeans, m_vOffset, 0x28);
VALIDATE_OFFSET(CTaskComplexFollowLeaderAnyMeans, m_bUseAnyMeans,
                0x34);
#pragma GCC diagnostic pop
