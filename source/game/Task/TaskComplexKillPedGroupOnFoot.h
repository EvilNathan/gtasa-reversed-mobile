#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
                                        // (via TaskAttack.h: CTask)

// CTaskComplexKillPedGroupOnFoot — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:1378,
// size 0x28). All 12 ledger symbols reimplemented in
// TaskComplexKillPedGroupOnFoot.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1015. It kills the members of ped group
// m_iGroupID one at a time: CreateFirstSubTask /
// CreateNextSubTask pick the nearest living group ped
// (ComputeNearestLivingGroupPed) and run subtask 1000
// (CTaskComplexKillPedOnFoot, built inline) on it; when no
// target is left they fall back to 200 (CTaskSimpleNone,
// first) or 422 (CTaskSimpleLookAbout, next). A finished
// 200/422 subtask ends the task (CreateSubTask(1302) is the
// default case, nullptr); any other finished subtask type
// also ends it, directly with nullptr.
//
// Quirks kept (TERAMATI): CreateNextSubTask dereferences
// m_pSubTask without a null check; CreateSubTask ignores
// its ped argument (the tail calls do not even set it up);
// the inline 1000 subtask keeps flag bits 0/1/3/7 of the
// allocation, then clears bit3 after registering the
// target; ComputeNearestLivingGroupPed excludes its
// fallback ped from the scan yet returns it when the scan
// finds nothing, and a candidate rejected by the
// player/wanted gate does not tighten the best distance.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU).
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. Inline-built subtasks (200/422/1000) get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CTaskComplexKillPedGroupOnFoot : public CTaskComplex {
public:
    // Registers a reference on currentPed when non-null.
    // The padding at 0x1C is left untouched (TERAMATI).
    CTaskComplexKillPedGroupOnFoot(int32 groupID,
                                   CPed* currentPed);
    // 0x5EC5FC (C1/C2)
    ~CTaskComplexKillPedGroupOnFoot() override;
    // 0x5EC660 / D0 0x5EC6A0

    CTask* Clone() const override; // 0x5EF3F0
    int32 GetTaskType() const override; // 0x5EF458, 1015
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5EC6E8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5ECAC0
    // Returns m_pSubTask unchanged. 0x5ECB34
    CTask* ControlSubTask(CPed* ped) override;

public: // protected in the original (DWARF)
    int32 m_iGroupID;    // 0x18
    CPed* m_pCurrentPed; // 0x20

    // ped argument unused (TERAMATI). Types: 200 none,
    // 422 look about, 1000 kill ped on foot, else nullptr.
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // 0x5EC798

    // Nearest living member of group m_iGroupID to ped,
    // skipping ped itself, dead members and members of
    // ped's own group. Unless leaderSearch is set, the
    // leader of ped's group first supplies a fallback:
    // its lock-on target when that is a ped, otherwise
    // the result of recursing on the leader. The fallback
    // is excluded from the scan but returned when the
    // scan finds nobody (TERAMATI).
    CPed* ComputeNearestLivingGroupPed(const CPed& ped,
                                       bool leaderSearch) const;
    // 0x5EC8F4
};
VALIDATE_SIZE(CTaskComplexKillPedGroupOnFoot, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexKillPedGroupOnFoot, m_iGroupID,
                0x18);
VALIDATE_OFFSET(CTaskComplexKillPedGroupOnFoot, m_pCurrentPed,
                0x20);
#pragma GCC diagnostic pop
