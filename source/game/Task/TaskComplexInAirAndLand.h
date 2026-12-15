#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // CPed/CEvent fwd-decls via
                                        // TaskAttack.h

// CTaskComplexInAirAndLand — original in Task/TaskJumpFall.cpp
// (DWARF decl Task/TaskJumpFall.h:250, size 0x20). All 12
// ledger symbols reimplemented in
// TaskComplexInAirAndLand.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 240 (0xF0). Flow (TERAMATI):
// CreateFirstSubTask makes a CTaskSimpleInAir (241) from the
// two flag bytes; ControlSubTask swaps it for a
// CTaskSimpleClimb (254) once the InAir subtask has found a
// climb entity (unless falling to death or climb is
// disabled); CreateNextSubTask turns a finished GetUp
// predecessor (207, TERAMATI type) into a new GetUp, and a
// finished InAir (241) into a CTaskSimpleLand (242) or, for
// a hard fall, a CTaskSimpleFall (207) — the non-death paths
// also play a ped audio event (58/59) and, for a player ped,
// post a CEventSoundQuiet (radius 55/70 or 60/75, the larger
// when wearing a balaclava, INFERENSI name from the callee).
//
// Quirks kept (TERAMATI): Clone and Serialize/CreateTask
// carry only m_bIsJumping/m_bIsFallingToDeath —
// m_bDisableClimb is reset by Clone and never saved; the
// ctor never writes bytes 0x1B..0x1F; CreateNextSubTask
// dereferences m_pSubTask with no null check; the climb
// height passed from ControlSubTask is 3 when
// edgeZ - pedZ < ms_fMinForStretchGrab - 0.3f and 0
// otherwise (not 1 as in CTaskComplexJump); the player-pad
// branch dereferences the player-data pointer at ped+0x540
// with no null check once a pad exists.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CPed/CEvent from
//   TaskAttack.h.
// - TaskSimpleInAir.h defines its own CTaskTimer, identical
//   to the one in TaskComplexFollowNodeRoute.h; the .cpp
//   renames it via a macro around that include until one
//   canonical definition exists.
// - TaskComplexJump.cpp builds this class inline by raw
//   offset (layout matches this header) and references its
//   vtable weakly; Events/EventHandler.cpp and
//   Task/TaskSimplePlayerOnFoot.cpp reach the ctor through
//   asm-label externs; tests/collision_stubs.cpp carries a
//   weak inert stub of the C1 ctor that this definition
//   supersedes. Point them at this header at dedupe.
// - The inline-constructed Fall/GetUp subtasks (no reversed
//   header yet) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CTaskComplexInAirAndLand : public CTaskComplex {
public:
    CTaskComplexInAirAndLand(bool isJumping,
                             bool isFallingToDeath);
    // 0x644CD0 (C1/C2)
    ~CTaskComplexInAirAndLand() override; // 0x644D1C / D0 0x644D20

    CTask* Clone() const override;      // 0x64D008
    int32 GetTaskType() const override; // 0x64D074, returns 240
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x644DE8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x644D44
    CTask* ControlSubTask(CPed* ped) override;     // 0x6451D8
    void Serialize() override;                     // 0x64D07C

    // Loads the two flag bytes (fence-guarded) and builds
    // the task from them (TERAMATI).
    static CTask* CreateTask(); // 0x585070

    // Declared in DWARF (TaskJumpFall.h:270-271) but with no
    // out-of-line symbol in the locked build (inlined in the
    // original, INFERENSI); declared only so the 12 ledger
    // symbols stay exact.
    void DisableClimb();
    bool IsClimbDisabled();

public: // protected in the original (INFERENSI; DWARF gives
        // no accessibility for the members)
    uint8 m_bIsJumping;        // 0x18
    uint8 m_bIsFallingToDeath; // 0x19
    uint8 m_bDisableClimb;     // 0x1A
    uint8 m_pad1B[5];          // 0x1B (never written by the ctor)
};
VALIDATE_SIZE(CTaskComplexInAirAndLand, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexInAirAndLand, m_bIsJumping, 0x18);
VALIDATE_OFFSET(CTaskComplexInAirAndLand, m_bIsFallingToDeath,
                0x19);
VALIDATE_OFFSET(CTaskComplexInAirAndLand, m_bDisableClimb, 0x1A);
#pragma GCC diagnostic pop
