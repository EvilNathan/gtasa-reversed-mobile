#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexBeStill — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:402, size 0x18, no members of
// its own). All 7 ledger symbols reimplemented in
// TaskComplexBeStill.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 274 (0x112). The ped stays where it is: on foot
// the subtask is an inline CTaskSimpleStandStill (type 203,
// duration 0, forever, blend 8.0f), in a vehicle a
// CTaskSimpleCarDrive (type 709) on the ped's vehicle.
// CreateNextSubTask recreates the first subtask (virtual
// slot 11) while the finished subtask is one of those two
// types, and ends the task (nullptr) otherwise.
//
// Quirks kept (TERAMATI): CreateNextSubTask dereferences
// m_pSubTask with no null check; ControlSubTask just returns
// m_pSubTask (ped unused, may be nullptr); Serialize saves
// only the (virtual) task type, then reports a mismatch
// against the hard-coded 274 via ClassSerializeError —
// GetTaskType is called twice on the match path, three
// times on the mismatch path; the inline StandStill leaves
// bytes 0x1E..0x1F and 0x22..0x23 untouched; Clone does not
// copy the subtask (fresh base state, m_pSubTask nullptr).
//
// The ctor (TaskBasic.h:406) and dtor were inline in the
// original header (INFERENSI: no C1/C2/D1/D2 symbol in the
// locked build, vtable slot 0 is CTaskComplex::~CTaskComplex
// and slot 1 the weak D0 0x5F9C70); both are inline here
// too. Clone/GetTaskType/Serialize are weak symbols in the
// locked build (0x5F9C94/0x5F9CD0/0x5F9CD8, also header
// bodies originally, INFERENSI) and are defined weak in the
// .cpp. Vtable _ZTV19CTaskComplexBeStill @ 0x835AE0
// (address point +0x10), 13 slots TERAMATI from
// relocations: 0 CTaskComplex D2, 1 own D0, 2 Clone,
// 3 CTaskComplex::GetSubTask, 4 CTaskComplex::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer,
// 7 CTaskComplex::MakeAbortable, 8 Serialize,
// 9 CTaskComplex::SetSubTask, 10 CreateNextSubTask,
// 11 CreateFirstSubTask, 12 ControlSubTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU; the canonical TaskComplex.h
//   also redefines it). CTask comes from TaskAttack.h via
//   that header.
// - Task/Task.cpp CreateTask case 274 constructs this class
//   inline (CTaskComplex C2 + vtable store) and
//   tests/collision_stubs.cpp carries a weak inert vtable
//   stub; point Task.cpp at this header and drop the stub.
// - CPed is forward-declared only; the .cpp reaches ped
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline-constructed StandStill subtask gets
//   its vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CPed;

class CTaskComplexBeStill : public CTaskComplex {
public:
    // Inline in the original (TaskBasic.h:406); no ctor
    // symbol in the locked build (TERAMATI).
    CTaskComplexBeStill() {}
    // Inline in the original; only the weak D0 0x5F9C70 is
    // emitted (calls CTaskComplex D2, then CTask operator
    // delete — TERAMATI). Slot 0 stays the base D2.
    ~CTaskComplexBeStill() override {}

    // Weak 0x5F9C94. Fresh task; subtask not copied.
    CTask* Clone() const override;
    // Weak 0x5F9CD0, returns 274.
    int32 GetTaskType() const override;
    // Weak 0x5F9CD8. Saves only the task type (see header
    // quirks); no fields exist to save.
    void Serialize() override;
    // 0x5EFC58. Subtask type 709 (CarDrive) or 203
    // (StandStill): tail-dispatch to virtual slot 11
    // (CreateFirstSubTask); anything else ends the task.
    // m_pSubTask dereferenced unchecked (quirk).
    CTask* CreateNextSubTask(CPed* ped) override;
    // 0x5EFCB8. In vehicle (ped+0x585 bit0): CarDrive on
    // ped+0x708 vehicle, no line-up utility, bool false.
    // On foot: inline StandStill(0, forever, not
    // till-stopped, 8.0f) (args INFERENSI from the field
    // stores, TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override;
    // 0x5EFD38. Returns m_pSubTask as-is; ped unused.
    CTask* ControlSubTask(CPed* ped) override;
};
VALIDATE_SIZE(CTaskComplexBeStill, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexBeStill, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
