#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexObserveTrafficLights — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:1099,
// size 0x28). All 12 ledger symbols reimplemented in
// TaskComplexObserveTrafficLights.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 224. CreateFirstSubTask tail-jumps through
// vtable slot 10, i.e. it is exactly CreateNextSubTask
// (virtual dispatch preserved). CreateNextSubTask: with no
// subtask or after a type-203 subtask (INFERENSI:
// CTaskSimpleStandStill, the type built below) it runs an
// animation (CTaskSimpleRunAnim, anim 4, blend 4.0, ped
// anim group at +0x630); after a type-400 subtask
// (INFERENSI: that RunAnim) it stands still for a random
// 3000..4999 ms; anything else finishes (nullptr).
// ControlSubTask keeps the subtask while
// CTrafficLights::LightForPeds() & 0xFF is nonzero
// (red/amber for peds); on green (0) it asks the subtask
// to abort with priority 0 and returns nullptr if it
// agrees (bit 0 of the result only, quirk). MakeAbortable
// always returns true without touching the subtask.
// m_timer is zeroed by the ctor and reset by Clone, but
// never read or serialised by any function of this class
// (quirk, TERAMATI); Serialize writes only the task type.
// DWARF also declares CreateTask/CreateSubTask, but the
// target has no out-of-line symbols for them (not in the
// ledger; BELUM TERBUKTI whether fully inlined), so they
// are not declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical copy in
//   TaskManager.h must not be included in the same TU).
// - CPed/CEvent are forward-declared only; externals are
//   reached via asm labels with the original mangled
//   names. The inline CTaskSimpleStandStill subtask gets
//   its vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.
// - TaskComplexObserveTrafficLightsAndAchieveHeading.cpp
//   still constructs this class inline (its comment
//   mislabels m_timer's fields); it can use this header
//   once integrated.

class CTaskComplexObserveTrafficLights : public CTaskComplex {
public:
    CTaskComplexObserveTrafficLights(); // 0x5F2654 (C1/C2)
    ~CTaskComplexObserveTrafficLights() override;
    // 0x5F268C (D1/D2) / D0 0x5F2690

    CTask* Clone() const override;      // 0x5FB720
    int32 GetTaskType() const override; // 0x5FB764, returns 224
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F26B4
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F26BC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F27A4
    CTask* ControlSubTask(CPed* ped) override;        // 0x5F27B0
    void Serialize() override;                        // 0x5FB76C

public: // protected in the original (INFERENSI)
    CTaskTimer m_timer; // 0x18
};
VALIDATE_SIZE(CTaskComplexObserveTrafficLights, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexObserveTrafficLights, m_timer, 0x18);
#pragma GCC diagnostic pop
