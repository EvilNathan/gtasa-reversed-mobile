#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexSignalAtPed — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:516, size 0x28). All 10 ledger
// rows (8 unique addresses; C1/C2 and D1/D2 alias) reimplemented
// in TaskComplexSignalAtPed.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1210 (0x4BA, device A/B r2 TERAMATI). CreateFirstSubTask makes the ped look at
// m_pPed (IK LookAt "TaskSignalAtPed") and turn to face it
// (subtask 920), unless m_pPed is null or the gang-anims gate
// (fast player vehicle / streaming very busy) is closed.
// CreateNextSubTask: after 920 a stand-still (203, the pause),
// after 203 an inline CTaskSimpleDoHandSignal, after 1214
// (run anim) another run anim (group 52, anim 279..286) when
// the "gangs" anim block is referenced and m_playAnimAtEnd;
// anything else ends the task. ControlSubTask keeps the
// "gangs" block referenced while the gate is open and points
// the ped heading at m_pPed.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU).
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline CTaskSimpleDoHandSignal (not reversed
//   yet) gets its vtable pointer from a weak extern
//   reference to the original vtable symbol, so host tests
//   link without stubbing it.
// - TaskComplexGangFollower.cpp still constructs this task
//   inline (MakeSignalAtPed, weak _ZTV23CTaskComplexSignalAtPed
//   reference); EventHandler.cpp, GroupEventHandler.cpp,
//   TaskComplexKillPedOnFoot.cpp and
//   TaskComplexInvestigateDeadPed.cpp declare the ctor/dtor
//   as externals; tests/collision_stubs.cpp has weak inert
//   stubs for the ctor/dtor. All can use this header / the
//   real symbols at dedupe.

class CPed;

class CTaskComplexSignalAtPed : public CTaskComplex {
public:
    // Quirk (TERAMATI): the int argument is never read — the
    // ctor always stores m_initialPause = 0, so the -1
    // "random pause" sentinel CreateNextSubTask checks for
    // cannot be set through the ctor (Clone included). The
    // padding bytes at 0x26..0x27 are left untouched.
    CTaskComplexSignalAtPed(CPed* ped, int32 initialPause,
                            uint8 playAnimAtEnd); // 0x62E098
    ~CTaskComplexSignalAtPed() override; // 0x62E104 / D0 0x62E160

    CTask* Clone() const override;      // 0x63125C
    int32 GetTaskType() const override; // 0x6312CC, returns 1210
    // ped argument is never read; m_pSubTask is dereferenced
    // unconditionally and its type re-queried per branch
    // (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62E1C4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62E304
    CTask* ControlSubTask(CPed* ped) override;     // 0x62E41C

public: // protected in the original (DWARF)
    CPed* m_pPed;            // 0x18
    int32 m_initialPause;    // 0x20
    uint8 m_playAnimAtEnd;   // 0x24 (bool8)
    uint8 m_animsReferenced; // 0x25 (bool8)
    uint8 m_pad26[2];        // 0x26
};
VALIDATE_SIZE(CTaskComplexSignalAtPed, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSignalAtPed, m_pPed, 0x18);
VALIDATE_OFFSET(CTaskComplexSignalAtPed, m_initialPause, 0x20);
VALIDATE_OFFSET(CTaskComplexSignalAtPed, m_playAnimAtEnd, 0x24);
VALIDATE_OFFSET(CTaskComplexSignalAtPed, m_animsReferenced, 0x25);
#pragma GCC diagnostic pop
