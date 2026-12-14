#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (minimal
                                        // DWARF layout lives there)

// CTaskComplexSequence — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:2069, size 0x70). All 17 ledger symbols
// reimplemented in TaskComplexSequence.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 244. Holds up to 8 prototype subtasks; CreateFirst/
// CreateNextSubTask return Clone()s of the prototypes (the CPed*
// argument is unused, TERAMATI). m_iRepeatMode 0 = play once,
// 1 = REPEAT_FOREVER, N > 1 = wrap until m_iRepeatProgress
// reaches N (the wrap that reaches N returns nullptr).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU). CTask comes from TaskAttack.h via it.
// - Local stand-ins named CTaskComplexSequence exist in
//   Vehicles/Heli.h, Vehicles/Train.h, Vehicles/CarAI.cpp,
//   Scripts/TheScripts.cpp and Scripts/RunningScript.cpp;
//   replace them with this header at dedupe.
// - DWARF also declares inline-only members with no ledger
//   symbol (SetRepeatMode, SetProgress, GetProgress,
//   Contains(CTask*), IsEmpty, GetTask, SetCanBeEmptied,
//   Register, DeRegister); not declared here — BELUM TERBUKTI
//   bodies, add when a caller needs them.

class CPed;
class CEvent;

class CTaskComplexSequence : public CTaskComplex {
public:
    enum : int32 { MAX_SEQUENCE_SIZE = 8 }; // DWARF TaskBasic.h:2073
    enum : int32 {                         // DWARF TaskBasic.h:2078
        REPEAT_NOT = 0,
        REPEAT_FOREVER = 1,
    };

    CTaskComplexSequence();           // 0x5F4D4C (C1/C2)
    ~CTaskComplexSequence() override; // 0x5F4D94 / D0 0x5F4EAC

    // Deletes every prototype subtask (vtable D0), nulls the
    // slots and zeroes m_iProgress/m_iRepeatMode/
    // m_iRepeatProgress. m_bCanBeEmptied and m_iRefCount are
    // left alone (quirk, TERAMATI).
    void Flush(); // 0x5F4DC8

    CTask* Clone() const override;     // 0x5FC3B8
    int32 GetTaskType() const override; // 0x5F4EE8, returns 244
    // Forwards to m_pSubTask with no null check (quirk).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FC4EC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F4EF0
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F5010
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;        // 0x5F5050

    // Same logic on caller-owned progress counters instead of
    // the members (m_iRepeatMode still comes from this).
    CTask* CreateFirstSubTask(CPed* ped, int32& progress,
                              int32& repeatProgress); // 0x5F5030
    CTask* CreateNextSubTask(CPed* ped, int32& progress,
                             int32& repeatProgress);  // 0x5F4F7C

    // First free slot wins, returns true (a nullptr task is
    // stored as-is). When full, the passed task is deleted and
    // false returned (TERAMATI).
    bool AddTask(CTask* task); // 0x5F5058
    // index <= 7 (signed; a negative index writes out of bounds,
    // quirk kept): deletes the old slot content, stores task.
    // index > 7: deletes task instead.
    void AddTask(int32 index, CTask* task); // 0x5F50F4

    bool Contains(int32 taskType); // 0x3AA9F0

public: // protected in the original (INFERENSI)
    int32 m_iProgress;       // 0x18
    uint8 m_pad1C[4];        // 0x1C, untouched by ctor (quirk)
    CTask* m_tasks[8];       // 0x20
    int32 m_iRepeatMode;     // 0x60
    int32 m_iRepeatProgress; // 0x64
    bool m_bCanBeEmptied;    // 0x68
    uint8 m_pad69[3];        // 0x69, untouched by ctor (quirk)
    int32 m_iRefCount;       // 0x6C
};
VALIDATE_SIZE(CTaskComplexSequence, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSequence, m_iProgress, 0x18);
VALIDATE_OFFSET(CTaskComplexSequence, m_tasks, 0x20);
VALIDATE_OFFSET(CTaskComplexSequence, m_iRepeatMode, 0x60);
VALIDATE_OFFSET(CTaskComplexSequence, m_iRepeatProgress, 0x64);
VALIDATE_OFFSET(CTaskComplexSequence, m_bCanBeEmptied, 0x68);
VALIDATE_OFFSET(CTaskComplexSequence, m_iRefCount, 0x6C);
#pragma GCC diagnostic pop
