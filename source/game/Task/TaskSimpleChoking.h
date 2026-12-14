#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleChoking — original in Task/TaskAttack.cpp (DWARF
// decl Task/TaskAttack.h:634, size 0x30). All 13 ledger rows
// (11 unique addresses; C1/C2 and D1/D2 alias) reimplemented in
// TaskSimpleChoking.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 263 (0x107). Anim group 0, anim ids 21
// (choking loop) and 10 (recovery), blend delta 4.0 (TERAMATI;
// anim names BELUM TERBUKTI). m_bIsTeargas is bool8 (uint8) in
// DWARF, m_bIsFinished is bool.
//
// Quirks kept (TERAMATI): MakeAbortable with priority outside
// 1..2 aborts and sets anim flags bit 2 but does NOT set
// m_bIsFinished, while priority 1..2 (with no event, or event
// priority >= 57) sets m_bIsFinished but does NOT set the flag
// bit; priority 1..2 with event priority < 57 refuses. The
// facing test in ProcessPed computes dx*fx + pedPos.x + dz*fz
// (dy*fy missing, pedPos.x included) and dereferences the ped
// matrix for the forward vector even though the position reads
// fall back to entity+8 when a matrix is null. When the timer
// expires on an anim whose id is not 21, ProcessPed only sets
// blend delta -4.0 and flags bit 2 (anim kept, callback kept);
// on id 21 it swaps to anim 10 and sets m_nTimeRemaining to
// the elapsed time, replacing it with a fresh 8000..11999 only
// when elapsed >= a first random 8000..11999 draw (a second
// draw). UpdateChoke always resets m_nTimeRemaining to
// 1000..1999 but only refreshes m_nTimeStarted when it also
// restarts the anim. BlendAnimation results are dereferenced
// (SetFinishCallback / speed store) without null checks.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset. Externals are reached
//   via asm labels with the original mangled names. Members
//   are public here, matching the other task headers.
// - EventHandler.cpp still calls this class through asm-label
//   externals; collision_stubs.cpp has weak inert stubs for
//   the ctor/UpdateChoke (integration dedupes).

class CTaskSimpleChoking : public CTaskSimple {
public:
    CPed* m_pAttacker;              // 0x10
    CAnimBlendAssociation* m_pAnim; // 0x18
    uint32 m_nTimeRemaining;        // 0x20
    uint32 m_nTimeStarted;          // 0x24
    uint8 m_bIsTeargas;             // 0x28 (bool8)
    bool m_bIsFinished;             // 0x29
    uint8 m_pad2A[6];               // 0x2A

    CTaskSimpleChoking(CPed* attacker,
                       uint8 isTeargas); // 0x5E200C
    ~CTaskSimpleChoking() override;      // 0x5E20AC / D0 0x5E2110

    CTask* Clone() const override;       // 0x5EE5F0
    int32 GetTaskType() const override;  // 0x5EE6A0, returns 263
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E217C
    bool ProcessPed(CPed* ped) override;              // 0x5E2248
    void Serialize() override;                        // 0x5EE6A8

    static CTask* CreateTask(); // 0x5854D4
    static void DeleteAnimChokeCB(CAnimBlendAssociation* anim,
                                  void* data); // 0x5E2238

    void UpdateChoke(CPed* ped, CPed* attacker,
                     uint8 isTeargas); // 0x5E24A8
};
VALIDATE_SIZE(CTaskSimpleChoking, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleChoking, m_pAttacker, 0x10);
VALIDATE_OFFSET(CTaskSimpleChoking, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleChoking, m_nTimeRemaining, 0x20);
VALIDATE_OFFSET(CTaskSimpleChoking, m_nTimeStarted, 0x24);
VALIDATE_OFFSET(CTaskSimpleChoking, m_bIsTeargas, 0x28);
VALIDATE_OFFSET(CTaskSimpleChoking, m_bIsFinished, 0x29);
#pragma GCC diagnostic pop
