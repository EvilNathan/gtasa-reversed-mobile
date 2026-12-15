#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                       // TaskAttack.h: CTask)

// CTaskComplexWaitForDryWeather — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:1907,
// size 0x18). All 11 ledger symbols reimplemented in
// TaskComplexWaitForDryWeather.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 236. No members of its own: the object is
// exactly a CTaskComplex. While it is raining hard enough
// the ped just stands still in 1000 ms slices; once the
// rain drops, the task ends.
//
// Quirks kept (TERAMATI): CreateNextSubTask keeps waiting
// while CWeather::Rain >= 0.2f (equality included) by
// tail-calling the virtual CreateFirstSubTask, and
// returns nullptr below that — a NaN Rain also returns
// nullptr, because the original b.ge is not taken for an
// unordered compare. The ped argument is unused by both
// CreateFirstSubTask and CreateNextSubTask (apart from
// being forwarded). CreateFirstSubTask builds the
// CTaskSimpleStandStill(1000, false, false, 8.0f) inline
// (no ctor call); bytes +0x1E..+0x1F and +0x22..+0x23 of
// that subtask are left as whatever the allocation
// contained. Clone is a
// fresh object (parent/subtask are not copied; they come
// from the base ctor). Serialize saves only the task
// type. There is no CreateTask row for this class in the
// ledger (how the save system recreates it is BELUM
// TERBUKTI here).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical
//   CTaskComplex copy in TaskManager.h must not be
//   included in the same TU). CTask/CTaskSimple come from
//   TaskAttack.h via it.
// - CPed is forward-declared only. Externals are reached
//   via asm labels with the original mangled names; the
//   inline-constructed StandStill gets its vtable pointer
//   from a weak extern reference to the original vtable
//   symbol, so host tests link without stubbing it.

class CPed;

class CTaskComplexWaitForDryWeather : public CTaskComplex {
public:
    CTaskComplexWaitForDryWeather(); // 0x5F4944 (C1/C2)
    ~CTaskComplexWaitForDryWeather() override;
    // 0x5F4974 (D1/D2) / D0 0x5F4978

    CTask* Clone() const override;      // 0x5FBFE8
    int32 GetTaskType() const override; // 0x5FC024, 236
    // Rain >= 0.2f: virtual CreateFirstSubTask(ped);
    // otherwise (incl. NaN) nullptr (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F499C
    // Inline CTaskSimpleStandStill(1000, false, false,
    // 8.0f); ped unused (TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F49CC
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F4A24
    void Serialize() override;                     // 0x5FC02C
};
VALIDATE_SIZE(CTaskComplexWaitForDryWeather, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWaitForDryWeather, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexWaitForDryWeather, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
