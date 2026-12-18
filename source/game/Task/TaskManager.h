#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskManager — original in Task/TaskManager.cpp (DWARF decl
// Task/TaskManager.h:28, size 0x60, no vtable). All 22 ledger
// symbols (20 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskManager.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...,
// 0x64DF40..0x64F09C). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Slot indices are never bounds-checked anywhere (TERAMATI):
// SetTask/GetSimplestTask(int)/FindTaskByType index m_tasks and
// SetTaskSecondary/GetTaskSecondary index m_tasksSecondary
// directly, so an out-of-range index reads/writes neighbouring
// members. SetTask's bool argument is never read (TERAMATI, no
// w3 use in 0x64E084..0x64E198).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CTaskComplex is
//   defined minimally below, identical to the copy in
//   TaskComplexFollowNodeRoute.h — do not include both headers
//   in one TU until deduped. Other TUs (Core/World.cpp,
//   Core/Interior.cpp, Core/GangWars.cpp, Core/GameLogic.cpp,
//   Core/PlayerInfo.cpp, Collision/Collision.h,
//   Vehicles/CarCtrl.cpp, Buildings/InteriorManager.cpp) carry
//   local CTaskManager stand-ins with a few methods; replace
//   those with this header at dedupe. Core/Pad.cpp,
//   Core/Camera.cpp, Core/Cam.cpp and Objects/Garage.cpp reach
//   FindActiveTaskByType/GetActiveTask/GetSimplestActiveTask
//   via asm labels with the same mangled names.
// - DWARF also declares GetTask(int) const, CountTasks (x2),
//   CountEvents (x2) and DeleteTaskOnServerMachine, but the
//   locked build has no out-of-line symbols for them
//   (inlined / not compiled in, INFERENSI); they are declared
//   only below so the 22 ledger symbols stay exact.
//   BELUM TERBUKTI: their bodies.

// CTaskComplex (DWARF Task.h:311, size 0x18). Virtual order
// TERAMATI from _ZTV12CTaskComplex relocations: CTask slots
// 0..8, SetSubTask 9 (0x5D7560), then three pure slots called
// as CreateNextSubTask 10 (from SetNextSubTask),
// CreateFirstSubTask 11 (from AddSubTasks) and ControlSubTask
// 12 (from ParentsControlChildren) — names INFERENSI from the
// call sites, slots TERAMATI. Note slot 9 is ProcessPed on
// CTaskSimple but SetSubTask here; callers disambiguate via
// IsSimpleTask. Bodies live in Task.cpp (not reversed here);
// declared only for vtable/ABI.
class CTaskComplex : public CTask {
public:
    CTask* m_pSubTask; // 0x10

    CTaskComplex();
    ~CTaskComplex() override;
    CTask* GetSubTask() const override;
    bool IsSimpleTask() const override;
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    virtual void SetSubTask(CTask* subTask);
    // Slots 10/11/12 are __cxa_pure_virtual in _ZTV12CTaskComplex
    // of ab39a4ce (TERAMATI), as are Clone/GetTaskType.
    virtual CTask* CreateNextSubTask(CPed* ped) = 0;
    virtual CTask* CreateFirstSubTask(CPed* ped) = 0;
    virtual CTask* ControlSubTask(CPed* ped) = 0;
};
VALIDATE_SIZE(CTaskComplex, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplex, m_pSubTask, 0x10);
#pragma GCC diagnostic pop

template <typename T>
class SArray;

class CTaskManager {
public:
    // Priority slots (DWARF TaskManager.h:33, unnamed enum).
    enum : int32 {
        TASK_PRIORITY_PHYSICAL_RESPONSE = 0,
        TASK_PRIORITY_EVENT_RESPONSE_TEMP = 1,
        TASK_PRIORITY_EVENT_RESPONSE_NONTEMP = 2,
        TASK_PRIORITY_PRIMARY = 3,
        TASK_PRIORITY_DEFAULT = 4,
        TASK_PRIORITY_MAX = 5,
    };
    // Secondary slots (DWARF TaskManager.h:45, unnamed enum).
    enum : int32 {
        TASK_SECONDARY_ATTACK = 0,
        TASK_SECONDARY_DUCK = 1,
        TASK_SECONDARY_SAY = 2,
        TASK_SECONDARY_FACIAL_COMPLEX = 3,
        TASK_SECONDARY_PARTIAL_ANIM = 4,
        TASK_SECONDARY_IK = 5,
        TASK_SECONDARY_MAX = 6,
    };

    CTask* m_tasks[TASK_PRIORITY_MAX];           // 0x00
    CTask* m_tasksSecondary[TASK_SECONDARY_MAX]; // 0x28
    CPed* m_pPed;                                // 0x58

    // Stores ped, then memsets the first 0x58 bytes (TERAMATI
    // order; observable result: all 11 slots null).
    CTaskManager(CPed* ped); // 0x64DF40 (C1/C2)
    // Deletes all 11 slot tasks (same body as Flush).
    ~CTaskManager(); // 0x64DF60 (D1/D2)

    // Replaces m_tasks[slot]: same pointer is a no-op, the old
    // task is deleted, subtasks are built (AddSubTasks), and
    // if the resulting leaf is not a simple task the whole
    // slot task is deleted and the slot nulled (TERAMATI).
    // The bool argument is ignored (TERAMATI).
    void SetTask(CTask* task, int32 slot, bool keep); // 0x64E084
    // Declared in DWARF, no symbol in the locked build.
    CTask* GetTask(int32 slot) const;
    // First non-null m_tasks slot, else nullptr.
    CTask* GetActiveTask() const; // 0x64E274
    CTask* GetSimplestActiveTask() const; // 0x64E2A4
    CTask* GetSimplestTask(int32 slot) const; // 0x64E308
    // Walks the active chain, then every secondary chain;
    // GetSubTask is called even on the matching task
    // (TERAMATI side effect).
    CTask* FindActiveTaskByType(int32 type) const; // 0x64E348
    CTask* FindTaskByType(int32 slot, int32 type) const; // 0x64E55C

    // As SetTask, on m_tasksSecondary[slot].
    void SetTaskSecondary(CTask* task, int32 slot); // 0x64E5C8
    CTask* GetTaskSecondary(int32 slot) const;      // 0x64E6D4
    // Pointer equality against the 6 secondary slots only;
    // HasTaskSecondary(nullptr) is true when any slot is empty
    // (TERAMATI quirk).
    bool HasTaskSecondary(const CTask* task) const; // 0x64E6E0
    // Deletes only ONE event-response task: the TEMP slot if
    // occupied, else the NONTEMP slot (TERAMATI quirk).
    void ClearTaskEventResponse(); // 0x64E734

    // Primary: processes the active task's simplest subtask,
    // at most 11 ParentsControlChildren/ProcessPed cycles
    // (TERAMATI cap); if the leaf is not simple before the
    // loop, the slot is deleted and secondary tasks are NOT
    // processed at all (TERAMATI quirk). Secondary: each slot
    // loops without a cap until its chain ends or ProcessPed
    // returns false; a non-simple leaf deletes the slot task.
    void ManageTasks(); // 0x64E870
    // Deletes all 11 slot tasks and nulls the slots.
    void Flush(); // 0x64EC28
    // Per slot: if MakeAbortable(ped, 2, nullptr) returns
    // true, delete (re-reading the slot) and null it; a false
    // return keeps the task (TERAMATI).
    void FlushImmediately(); // 0x64ED4C
    // Declared in DWARF, no symbols in the locked build.
    int32 CountTasks(SArray<CTask*>& tasks) const;
    int32 CountEvents() const;
    void DeleteTaskOnServerMachine(CTask* task);

    // Leaf of the GetSubTask chain; nullptr in, nullptr out.
    static CTask* GetSimplestTask(CTask* task); // 0x64E238
    // StopTimer(event) on the 5 primary slots only, never on
    // secondary tasks (TERAMATI quirk).
    void StopTimers(const CEvent* event); // 0x64EFFC

private:
    // Builds the subtask chain under task until a simple task
    // is reached; a null CreateFirstSubTask hands the parent
    // to SetNextSubTask.
    void AddSubTasks(CTask* task); // 0x64E198
    // Asks task (then its parents) for the next subtask; a
    // null answer clears the subtask and climbs to the parent.
    void SetNextSubTask(CTask* task); // 0x64E788
    // Lets each complex task in the chain re-control its
    // subtask; on a change the old subtask gets
    // MakeAbortable(ped, 1, nullptr) (result ignored, and a
    // null old subtask is dereferenced — TERAMATI quirk)
    // before SetSubTask replaces (and deletes) it.
    void ParentsControlChildren(CTask* task); // 0x64EAF0
    // Declared in DWARF, no symbols in the locked build.
    static void CountTasks(CTask* task, int32& count,
                           SArray<CTask*>& tasks);
    static void CountEvents(CTask* task, int32& count);
};
VALIDATE_SIZE(CTaskManager, 0x60);
VALIDATE_OFFSET(CTaskManager, m_tasks, 0x0);
VALIDATE_OFFSET(CTaskManager, m_tasksSecondary, 0x28);
VALIDATE_OFFSET(CTaskManager, m_pPed, 0x58);
