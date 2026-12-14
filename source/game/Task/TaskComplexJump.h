#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // CPed/CEvent fwd-decls via
                                        // TaskAttack.h

// CTaskComplexJump — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:594, size 0x20). All 13 ledger
// symbols reimplemented in TaskComplexJump.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 211 (0xD3). Flow: CreateFirstSubTask makes a
// CTaskSimpleJump (210); when it finishes, CreateNextSubTask
// picks CTaskSimpleHitHead (500, head hit), CTaskSimpleClimb
// (254, climb entity found and m_nForceClimb != -1),
// CTaskComplexInAirAndLand (240) or the terminal type 1302
// (CreateSubTask clears ped flag bit 9 and returns nullptr).
// Ped flags are the uint64 at ped+0x584 (TERAMATI): bit 9
// (0x200) is set when leaving the jump for climb/land and
// cleared by 1302; bit 10 (0x400) is set on the head-hit path
// and cleared on the 240/500/not-jumped paths; MakeAbortable
// clears both on a successful abort.
//
// Quirks kept (TERAMATI): a jump subtask that never jumped
// still goes through the 1302 terminal path (clearing both
// flag bits); CreateSubTask(254) with no jump subtask (or a
// non-jump subtask) silently falls back to InAirAndLand;
// Serialize saves only m_nForceClimb, not
// m_bUsePlayerLaunchForce; MakeAbortable forwards to the
// subtask with no null check, and its event-type query is
// issued twice for non-damage events.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU); CTask/CPed/CEvent from TaskAttack.h.
// - Events/EventHandler.cpp and Task/TaskSimplePlayerOnFoot.cpp
//   reach the ctor through asm-label externs; point them at
//   this header. tests/collision_stubs.cpp carries weak inert
//   stubs of the C1/C2 ctors that this definition supersedes.
// - The inline-constructed InAirAndLand subtask gets its
//   vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it. CTaskSimpleJump/CTaskSimpleClimb subtasks use
//   their reversed headers/ctors (their ctors were inlined in
//   the original, byte-equal field writes TERAMATI).

class CTaskComplexJump : public CTaskComplex {
public:
    // forceClimb (INFERENSI name): 1 forces the jump's edge
    // search and the climb's force flag, -1 forbids climbing.
    explicit CTaskComplexJump(int32 forceClimb); // 0x647668 (C1/C2)
    ~CTaskComplexJump() override; // 0x6476A4 / D0 0x6476A8

    CTask* Clone() const override;      // 0x64D73C
    int32 GetTaskType() const override; // 0x64D798, returns 211
    // Priority 1 with a damage event (type 9, int32 at +0x24
    // == 54, byte +0x48 set, byte +0x0D set — CEventDamage
    // fields, INFERENSI) or an event of type 10 aborts at
    // once; otherwise forwards to m_pSubTask (no null check).
    // Any successful abort clears ped flag bits 9+10.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6476CC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x647794
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x647B28
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;        // 0x647BB0
    void Serialize() override;                        // 0x64D7A0

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 13 ledger symbols stay exact.
    void SetUsePlayerLaunchForce(bool use);

public: // protected in the original (INFERENSI)
    int32 m_nForceClimb;          // 0x18
    bool m_bUsePlayerLaunchForce; // 0x1C
    uint8 m_pad1D[3];             // 0x1D

    // 210 Jump, 240 InAirAndLand, 254 Climb (fallback 240),
    // 500 HitHead, 1302 terminal nullptr, else nullptr.
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x64789C
};
VALIDATE_SIZE(CTaskComplexJump, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexJump, m_nForceClimb, 0x18);
VALIDATE_OFFSET(CTaskComplexJump, m_bUsePlayerLaunchForce, 0x1C);
#pragma GCC diagnostic pop
