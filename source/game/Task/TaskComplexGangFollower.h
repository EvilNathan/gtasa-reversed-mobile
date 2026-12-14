#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexGangFollower — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:99, size 0x60). All 13 ledger
// symbols reimplemented in TaskComplexGangFollower.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1207. Subtask types handled/created: 203 stand
// still, 426 turn to face entity, 709 (re-runs
// CreateFirstSubTask), 907 seek entity, 912 wander (gang),
// 1210 pass object, plus inline signal-at-ped and pause
// tasks. The "gangs" anim block is referenced while the
// player is far/slow (same inlined gate as the gang leader)
// and released otherwise and in the destructor.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - CPed/CPedGroup are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   Inline-constructed objects (seek entity + its XY-offset
//   calculator, signal at ped, pause, pass object, pass
//   object event) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.
// - The static data members below are declared only (values
//   TERAMATI in .rodata: 8, 64, 5, 25, 9, 8); their
//   definitions live with the original data, not in the
//   ledger function set, so defining them here would add
//   symbols beyond the 13 ledger rows.

class CPed;
class CPedGroup;

class CTaskComplexGangFollower : public CTaskComplex {
public:
    static const float ms_fDistFromLeaderCanStop;     // 8
    static const float ms_fDistFromLeaderCanStopSqr;  // 64
    static const float ms_fTargetSlowDownDist;        // 5
    static const float ms_fTargetSlowDownDistSqr;     // 25
    static const float ms_fLeaderIsMovingDeltaDistSqr; // 9
    static const int32 ms_iMaxStaticCounter;          // 8
    static uint32 ms_nUseClimbing;

    // Quirks (TERAMATI): the unused high bits of the flags
    // byte at 0x51 and, when leader is null,
    // m_leaderInitialPos are left as whatever the allocation
    // contained; m_followLeader/m_usingStandingStillOffsets
    // start set, m_animsReferenced/m_leaveGroup clear, and
    // m_inPlayersGroup is leader == FindPlayerPed(0).
    CTaskComplexGangFollower(CPedGroup* pedGroup, CPed* leader,
                             uint8 groupMembershipIndex,
                             CVector offsetPos,
                             float targetRadius); // 0x629AB4
    ~CTaskComplexGangFollower() override; // 0x629BB4 / D0 0x629C18

    // Clone re-runs the constructor with m_offsetPos (not
    // m_initialOffsetPos) and then copies only m_followLeader
    // from the source (TERAMATI).
    CTask* Clone() const override;      // 0x629CE0
    int32 GetTaskType() const override; // 0x631138, returns 1207
    // priority/event are forwarded to the subtask untouched;
    // on success (or no subtask) ped flag bits 22 and 48 at
    // +0x58C are cleared (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x629C84
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x629E04
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62A1E8
    CTask* ControlSubTask(CPed* ped) override;     // 0x62A4C8

    // Writes m_offsetPos into offsetPos after possibly
    // recomputing it (TERAMATI): while the leader move state
    // (+0x550) is 4/6/7 the formation offset for
    // m_groupMembershipIndex + 8 is rotated by the leader
    // matrix and m_usingStandingStillOffsets clears;
    // otherwise, when the leader moved more than 3.0 from
    // m_leaderInitialPos or standing offsets are not in use,
    // the standing formation offset for the index is taken
    // and m_leaderInitialPos/m_usingStandingStillOffsets are
    // updated. m_pLeader is dereferenced unconditionally.
    void CalculateOffsetPosition(CVector& offsetPos); // 0x62A3A4
    void SetFollowLeader(uint8 followLeader);         // 0x62B0D0

public: // protected in the original (DWARF)
    CPedGroup* m_pPedGroup;       // 0x18
    CPed* m_pLeader;              // 0x20 (registered reference)
    CVector m_leaderInitialPos;   // 0x28
    CVector m_offsetPos;          // 0x34
    CVector m_initialOffsetPos;   // 0x40
    float m_targetRadius;         // 0x4C
    uint8 m_groupMembershipIndex; // 0x50
    uint8 m_animsReferenced : 1;        // 0x51 bit0
    uint8 m_leaveGroup : 1;             // 0x51 bit1
    uint8 m_followLeader : 1;           // 0x51 bit2
    uint8 m_inPlayersGroup : 1;         // 0x51 bit3
    uint8 m_usingStandingStillOffsets : 1; // 0x51 bit4
    uint8 m_pad52[2];             // 0x52
    CTaskTimer m_exhaleTimer;     // 0x54
};
VALIDATE_SIZE(CTaskComplexGangFollower, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGangFollower, m_pPedGroup, 0x18);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_pLeader, 0x20);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_leaderInitialPos, 0x28);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_offsetPos, 0x34);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_initialOffsetPos, 0x40);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_targetRadius, 0x4C);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_groupMembershipIndex, 0x50);
VALIDATE_OFFSET(CTaskComplexGangFollower, m_exhaleTimer, 0x54);
#pragma GCC diagnostic pop
