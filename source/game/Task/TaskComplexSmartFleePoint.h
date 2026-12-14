#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexSmartFleePoint — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:149, size 0x50). All 15 ledger
// symbols reimplemented in TaskComplexSmartFleePoint.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 910 (0x38e). Subtask types created here: 203 stand
// still, 244 tired sequence (only when m_iMoveState == 6, else
// nullptr), 714 leave any car (built inline), 912 wander-flee
// (Wander ctor + WanderFlee vtable). CreateNextSubTask maps
// 203 -> 244, 244 -> 1302 (CreateSubTask yields nullptr for
// it), 714 -> 912 with a fresh flee dir, anything else ->
// nullptr. MakeAbortable with priority 0 sets m_iFleeTime to
// -1 and restarts the timer with duration -1 before delegating
// to the subtask unchecked (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - Local stand-ins / asm-label references to this class exist
//   in Events/EventHandler.cpp (ctor + ms_fSafeDistance /
//   ms_iFleeTime); replace them with this header at dedupe.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline
//   subtasks get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CTaskComplexSmartFleePoint : public CTaskComplex {
public:
    static const float ms_fSafeDistance; // 0x7606DC, 60
    static const int32 ms_iFleeTime;     // 0x7606E0, 1000000
    static const int32 ms_iRecoveryTime; // 0x7606E4, 2000

    // m_vStartPos and the padding after m_bScream are left as
    // whatever the allocation contained (quirk, TERAMATI);
    // m_iMoveState starts at 7. The timer is started with
    // duration fleeTime unless fleeTime == -1.
    CTaskComplexSmartFleePoint(const CVector& fleePos, bool scream,
                               float safeDistance, int32 fleeTime);
    // 0x6260F4 (C1/C2)
    ~CTaskComplexSmartFleePoint() override; // 0x626194 / D0 0x626198

    CTask* Clone() const override;      // 0x627E20, fresh timer
    int32 GetTaskType() const override; // 0x627EC4, returns 910
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6261BC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6263F0
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x626490
    CTask* ControlSubTask(CPed* ped) override;        // 0x626520

    // No-op unless the ped's current primary task (intelligence
    // +0x28, name INFERENSI) is a 912 wander task, which then
    // ContinueFrom()s this task's subtask.
    void SetDefaultTaskWanderDir(CPed* ped) const; // 0x6261F0
    // Node heading of (pedPos - m_vFleePos), truncated to a
    // byte (TERAMATI).
    uint8 ComputeFleeDir(CPed* ped) const; // 0x626244
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x62627C
    // Exact float compares: an unchanged pos+distance only
    // updates m_bScream; otherwise m_bNewFleePoint is set.
    void SetFleePosition(const CVector& fleePos, float safeDistance,
                         bool scream); // 0x626804

public: // private in the original (DWARF, INFERENSI)
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves m_vStartPos untouched in the ctor (quirk
    // above), so no member may be defaulted.
    union { CVector m_vStartPos; }; // 0x18
    union { CVector m_vFleePos; };  // 0x24
    bool m_bScream;                 // 0x30
    uint8 m_pad31[3];               // 0x31, untouched by ctor
    int32 m_iFleeTime;              // 0x34
    float m_fSafeDistance;          // 0x38
    int32 m_iMoveState;             // 0x3C
    CTaskTimer m_timer;             // 0x40
    uint8 m_iFleeDir;               // 0x4C
    bool m_bNewFleePoint;           // 0x4D
    uint8 m_pad4E[2];               // 0x4E
};
VALIDATE_SIZE(CTaskComplexSmartFleePoint, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_vStartPos, 0x18);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_vFleePos, 0x24);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_bScream, 0x30);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_iFleeTime, 0x34);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_fSafeDistance, 0x38);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_iMoveState, 0x3C);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_timer, 0x40);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_iFleeDir, 0x4C);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_bNewFleePoint, 0x4D);
#pragma GCC diagnostic pop
