#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // CPed/CEvent fwd-decls via
                                        // TaskAttack.h

// CTaskComplexStuckInAir — original in Task/TaskJumpFall.cpp
// (DWARF decl Task/TaskJumpFall.h:893, size 0x18, no members of
// its own). All 12 ledger symbols reimplemented in
// TaskComplexStuckInAir.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 515 (0x203). Flow (TERAMATI): the ped
// intelligence stuck checker (intel at ped+0x538, m_nStuck
// uint16 at intel+0x412, DWARF CPedStuckChecker) drives the
// state machine over subtask types 203 StandStill, 208
// FallAndGetUp, 211 Jump and 908 FleePoint; 1302 is the
// terminal type CreateSubTask maps to nullptr.
// CreateFirstSubTask starts at 208 when m_nStuck == 2, else
// 203. ControlSubTask additionally lets a player ped steer
// (desired heading at ped+0x6C8) and jump out of the 203
// stand-still, fades anims 116..121, and aborts the old
// subtask (MakeAbortable(ped, 1, nullptr)) whenever the
// returned subtask differs from m_pSubTask.
//
// Quirks kept (TERAMATI): CreateNextSubTask/ControlSubTask
// dereference m_pSubTask with no null check, and Control's
// 208/211 paths call GetSubTask() repeatedly instead of
// caching it; the 908 flee point dereferences the ped matrix
// basis vectors unconditionally (only the position read
// falls back to ped+0x08 when there is no matrix) and picks
// its side from rand() & 1; Serialize saves only the task
// type; the pad from GetPadFromPlayer is used with no null
// check once player data (ped+0x540) exists.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CPed/CEvent from
//   TaskAttack.h.
// - Events/EventHandler.cpp reaches the ctor through an
//   asm-label extern and tests/collision_stubs.cpp carries
//   a weak inert stub of the C1 ctor that this definition
//   supersedes; point them at this header at dedupe. (The
//   CEventStuckInAir references are a different class.)
// - FallAndGetUp/Jump subtasks are built through their
//   reversed headers/ctors (their ctors were inlined in the
//   original, byte-equal field writes TERAMATI);
//   StandStill has no reversed header yet and is built via
//   its extern ctor.

class CTaskComplexStuckInAir : public CTaskComplex {
public:
    CTaskComplexStuckInAir(); // 0x64C3D4 (C1/C2)
    ~CTaskComplexStuckInAir() override; // 0x64C404 / D0 0x64C408

    CTask* Clone() const override;      // 0x64DE54
    int32 GetTaskType() const override; // 0x64DE90, returns 515
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x64C5FC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x64C6CC
    CTask* ControlSubTask(CPed* ped) override;     // 0x64C6F0
    void Serialize() override;                     // 0x64DE98

    // Declared in DWARF (TaskJumpFall.h:916) but with no
    // out-of-line symbol in the locked build (inlined in
    // the original, INFERENSI); declared only so the 12
    // ledger symbols stay exact.
    static CTask* CreateTask();

public: // protected in the original (INFERENSI; DWARF gives
        // no accessibility for CreateSubTask)
    // 203 StandStill, 208 FallAndGetUp, 211 Jump, 908
    // FleePoint, anything else (incl. 1302) nullptr.
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x64C42C
};
VALIDATE_SIZE(CTaskComplexStuckInAir, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexStuckInAir, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexStuckInAir, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
