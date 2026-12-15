#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEntity fwd
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexInWater — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:3145, size 0x18, no members of its
// own). All 11 ledger symbols reimplemented in
// TaskComplexInWater.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 268 (0x10C). CreateFirstSubTask picks, in order:
// a CTaskSimpleSwim(nullptr, nullptr) for a player ped or a
// sunbather model; an inline CTaskComplexDie (meansOfDeath
// 53, animGroup 0, animID 140, blendDelta 4.0f, animSpeed
// 0.0f, flags false, fallToDeathDir 0) when the ped
// drowns in water; a CTaskSimpleSwim(nullptr, leader) when
// the ped's group leader has player data; a
// CTaskSimpleSwim(&target, nullptr) copying the vector at
// +0x14 of the ped intelligence's type-900 task when
// CharCreatedBy == 2 and that task exists; otherwise a
// CTaskSimpleRunAnim(0, 14, 8.0f, false). CreateNextSubTask
// only continues from a type-1304 swim subtask that has a
// climb entity: it sets ped flag bit9, then builds a
// CTaskSimpleClimb from the swim task's climb entity, edge
// vector, edge heading and edge surface type, with
// heightForAnim 3 when edge.z - ped.z is below
// CTaskSimpleClimb::ms_fMinForStretchGrab (1.4f) and 1
// otherwise, forceClimb false. ControlSubTask returns the
// current subtask unchanged.
//
// Quirks kept (TERAMATI): CreateNextSubTask dereferences
// m_pSubTask unchecked and sets the ped flag before
// allocating the climb task; a NaN height difference takes
// the heightForAnim 3 branch (the original compares with
// fcmp and branches on lt, which is true for unordered);
// CreateFirstSubTask calls GetLeader() up to three times
// and FindTaskByType(900) twice, dereferencing the second
// result of each unchecked; the inline die task preserves
// the upper 5 bits of the fresh allocation's 0x2C byte and
// leaves +0x34..+0x37 untouched; Serialize calls
// GetTaskType() up to three times.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask from TaskAttack.h.
// - Events/EventHandler.cpp and Task/Task.cpp reach the
//   ctor through asm-label externs; point them at this
//   header. tests/collision_stubs.cpp carries a weak inert
//   stub of the ctor that this definition supersedes.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline die subtask gets its vtable pointer
//   from a weak extern reference to the original vtable
//   symbol, so host tests link without stubbing it.

class CTaskComplexInWater : public CTaskComplex {
public:
    CTaskComplexInWater(); // 0x5F8C7C (C1/C2)
    ~CTaskComplexInWater() override; // 0x5F8CAC / D0 0x5F8CB0

    CTask* Clone() const override;     // 0x5FD048
    int32 GetTaskType() const override; // 0x5FD084, returns 268
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F8CD4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F8DA0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F8F08
    void Serialize() override;                     // 0x5FD08C
};
VALIDATE_SIZE(CTaskComplexInWater, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexInWater, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexInWater, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
