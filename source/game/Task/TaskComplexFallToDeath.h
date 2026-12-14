#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask,
                                        // AnimationId and CVector
                                        // via TaskAttack.h/Vector.h

// CTaskComplexFallToDeath — original in Task/TaskJumpFall.cpp
// (DWARF decl Task/TaskJumpFall.h:428, size 0x30). All 14 ledger
// symbols reimplemented in TaskComplexFallToDeath.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 277 (0x115). CreateFirstSubTask nudges the
// ped (ApplyMoveForce with m_NudgeVec.xy * ms_LateralForceMagnitude
// and a vertical force picked by m_bFallingOverRailing), picks
// m_KnockedBackAnimID from m_NudgeDir ({26,27,24,25}), and returns
// an inline-built CTaskSimpleInAir (241, size 0x50). When that
// finishes, CreateNextSubTask returns an inline CTaskSimpleLand
// (242, size 0x20; impact anim 24 when |ped vel.z| >= 0.1, else
// anim -1). When Land finishes and the ped is still falling fast
// (|vel.z| >= 0.01 and no/vehicle-like entity at ped+0x6F8) it
// goes InAir again once (m_bReadyToDie); otherwise it blends the
// death anim 24 (unless landed with impact), clears the ped's
// tasks and returns CTaskSimpleDead (size 0x18). ControlSubTask
// swaps in CTaskComplexDie when the ped flag word at +0x64 bit8
// is set, and forces the Land subtask when the fall settles.
// CalcFall is static: it shuffles {0,1,2,3} with 8 rand() swaps
// and tries only the first two directions, line-of-sight testing
// past the edge (see .cpp).
//
// Quirks kept (TERAMATI): the ctor preserves bits 5..7 of the
// fresh allocation's 0x2D flags byte and truncates the int dir
// to uint8; MakeAbortable only acts at priority 2 (kills both
// anim blends with -1000.0f, returns true) and never consults
// the subtask; CreateFirstSubTask rewrites ped+0x58C with its
// own value before clearing ped+0x584 bit0; CalcFall writes
// dirOut on every tried direction even when it returns false,
// leaves overRailingOut untouched unless it returns true, and
// dereferences the ped matrix for the direction vector even
// though the position read has a no-matrix fallback.
// Deviation: ControlSubTask's CTaskComplexDie ctor call leaves
// the 9th (stack) bool argument unset in the original — the
// stack slot holds the saved `this` pointer's low byte
// (TERAMATI); we pass false instead (what the original ctor
// makes of that byte is BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU); CTask/AnimationId from TaskAttack.h.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline subtasks get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.
// - EventHandler.cpp already declares CalcFall via an asm label
//   with the same mangled name; TaskComplexDie.cpp declares the
//   ctor the same way. Both resolve to the definitions here.

class CTaskComplexFallToDeath : public CTaskComplex {
public:
    // Mutable statics in the original .data (TERAMATI values):
    static float ms_NearEdgeDist;            // 0x88CDF0, 1.5
    static float ms_FallVerticalDistance;    // 0x88CDF4, 4.0
    static float ms_PedChestHeightOffset;    // 0x88CDF8, 0.375
    static float ms_PedShinHeightOffset;     // 0x88CDFC, 0.5
    static float ms_NoRailingVerticalForce;  // 0x88CE00, 4.5
    static float ms_OverRailingVerticalForce; // 0x88CE04, 9.0
    static float ms_LateralForceMagnitude;   // 0x88CE08, 6.0

    // fallingOverRailing/tumbleWhilstFalling are bits 3/4 of
    // the flags byte at 0x2D (INFERENSI parameter names from
    // the DWARF member names they land in).
    CTaskComplexFallToDeath(int32 nudgeDir,
                            const CVector& nudgeVec,
                            bool fallingOverRailing,
                            bool tumbleWhilstFalling);
    // 0x6461BC (C1/C2)
    ~CTaskComplexFallToDeath() override; // 0x646240 / D0 0x646244

    CTask* Clone() const override;        // 0x64D43C
    int32 GetTaskType() const override;   // 0x64D4BC, returns 277
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x646268
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6463FC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6462DC
    CTask* ControlSubTask(CPed* ped) override;     // 0x6465F0
    void Serialize() override;                     // 0x64D4C4

    static CTask* CreateTask(); // 0x585848

    // Static in the original (no this, TERAMATI). Returns true
    // and sets dir/overRailing when the ped can fall to death
    // in that direction.
    static bool CalcFall(CPed* ped, int32& dir,
                         bool& overRailing); // 0x646744

public: // protected in the original (access BELUM TERBUKTI)
    CVector m_NudgeVec;              // 0x18
    AnimationId m_KnockedBackAnimID; // 0x24, -1 until first subtask
    AnimationId m_DeathAnimID;       // 0x28, -1 until dying
    uint8 m_NudgeDir;                // 0x2C
    uint8 m_bReadyToDie : 1;         // 0x2D bit0
    uint8 m_bDying : 1;              // bit1
    uint8 m_bLandedWithImpact : 1;   // bit2
    uint8 m_bFallingOverRailing : 1; // bit3
    uint8 m_bTumbleWhilstFalling : 1; // bit4
    // bits 5..7 of 0x2D and bytes 0x2E..0x2F are padding the
    // ctor leaves as whatever the allocation contained.
};
VALIDATE_SIZE(CTaskComplexFallToDeath, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFallToDeath, m_NudgeVec, 0x18);
VALIDATE_OFFSET(CTaskComplexFallToDeath, m_KnockedBackAnimID, 0x24);
VALIDATE_OFFSET(CTaskComplexFallToDeath, m_DeathAnimID, 0x28);
VALIDATE_OFFSET(CTaskComplexFallToDeath, m_NudgeDir, 0x2C);
#pragma GCC diagnostic pop
