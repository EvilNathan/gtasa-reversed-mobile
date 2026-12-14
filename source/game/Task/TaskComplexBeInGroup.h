#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexBeInGroup — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2262, size 0x48). All 15 ledger
// symbols reimplemented in TaskComplexBeInGroup.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 243. The group intelligence is reached as
// CPedGroups::ms_groups[m_iGroupID] + 0x60 (stride 0x4A0;
// intelligence offset INFERENSI from the other group tasks).
// CreateFirst/CreateNext/MonitorMain adopt the group's main
// task (storing it + its type, returning its Clone, type 200
// when the group has none); MonitorSecondary mirrors the
// group's secondary task into the ped's task-manager slot.
// Quirks kept: CreateNextSubTask reports the current subtask
// finished even when it is nullptr, MakeAbortable and
// MonitorMain dereference m_pSubTask with no null check,
// MonitorSecondary queries the old slot twice when occupied,
// and CreateTask loads but discards the serialized ped ref
// (m_pPed stays nullptr).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical CTaskComplex copy in TaskManager.h must not be
//   included in the same TU).
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CPed;
class CEvent;

class CTaskComplexBeInGroup : public CTaskComplex {
public:
    // Padding bytes (0x1D..0x1F, 0x34..0x37, 0x44..0x47) are
    // left as whatever the allocation contained (quirk,
    // TERAMATI).
    CTaskComplexBeInGroup(int32 groupID, bool isLeader); // 0x5F5430
    ~CTaskComplexBeInGroup() override; // 0x5F5490 / D0 0x5F5494

    CTask* Clone() const override;      // 0x5FC4FC
    int32 GetTaskType() const override; // 0x5FC56C, returns 243
    // priority 2 first reports/clears the stored main and
    // secondary group tasks, then always forwards to the
    // subtask (no null check, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F54B8
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F5570
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F5610
    CTask* ControlSubTask(CPed* ped) override;        // 0x5F56B4
    void Serialize() override;                        // 0x5FC574

    // Inline in the original header (no ledger symbol).
    int32 GetGroupID() const { return m_iGroupID; }
    bool IsLeader() const { return m_bIsLeader; }

    static CTask* CreateTask(); // 0x5851EC

public: // private in the original (DWARF: no accessibility)
    CTask* MonitorMainGroupTask(CPed* ped);      // 0x5F5848
    void MonitorSecondaryGroupTask(CPed* ped);   // 0x5F56E0

    int32 m_iGroupID;                    // 0x18
    bool m_bIsLeader;                    // 0x1C
    uint8 m_pad1D[3];                    // 0x1D
    CPed* m_pPed;                        // 0x20
    const CTask* m_pTaskMainGroup;       // 0x28
    int32 m_iTaskMainGroupType;          // 0x30, 200 = none
    uint8 m_pad34[4];                    // 0x34
    const CTask* m_pTaskSecondaryGroup;  // 0x38
    int32 m_iTaskSecondaryGroupSlot;     // 0x40, -1 = none
    uint8 m_pad44[4];                    // 0x44
};
VALIDATE_SIZE(CTaskComplexBeInGroup, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_iGroupID, 0x18);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_bIsLeader, 0x1C);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_pPed, 0x20);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_pTaskMainGroup, 0x28);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_iTaskMainGroupType, 0x30);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_pTaskSecondaryGroup, 0x38);
VALIDATE_OFFSET(CTaskComplexBeInGroup, m_iTaskSecondaryGroupSlot,
                0x40);
#pragma GCC diagnostic pop
