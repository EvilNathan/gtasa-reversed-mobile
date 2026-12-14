#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexFleePoint — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:42, size 0x48). All 14 ledger
// symbols (12 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskComplexFleePoint.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names are
// INFERENSI (layout/offsets TERAMATI).
//
// Task type 908 (0x38c). Subtask types created here: 244
// tired sequence (unconditional, unlike SmartFleePoint), 714
// leave any car (built inline, int16 field = 1 here vs 0x100
// in SmartFleePoint), 900 simple go to point, 903 go to point
// and stand still. CreateNextSubTask calls GetTaskType twice
// and discards the first result (quirk, TERAMATI); it maps
// 903 -> 244, 900 -> 903 when the target is beyond the safe
// distance from the flee point else 900 again, 714 -> 900
// with a fresh target, anything else -> nullptr.
// MakeAbortable with priority 0 sets m_iFleeTime to -1 and
// restarts the timer with duration -1 before delegating to
// the subtask unchecked (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - Local asm-label references to this class exist in
//   Events/EventHandler.cpp (ctor + ms_fSafeDistance /
//   ms_iFleeTime); replace them with this header at dedupe.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline
//   leave-any-car subtask gets its vtable pointer from a weak
//   extern reference to the original vtable symbol, so host
//   tests link without stubbing it.

class CTaskComplexFleePoint : public CTaskComplex {
public:
    static const float ms_fSafeDistance; // 0x7606B4, 60
    static const int32 ms_iFleeTime;     // 0x7606B8, 1000000
    static const float ms_fThetaRange;   // 0x7606BC, 0.33
    static const float ms_fMinDist;      // 0x7606C0, 3
    static const float ms_fMaxDist;      // 0x7606C4, 6
    static const int32 ms_iRecoveryTime; // 0x7606C8, 2000

    // m_vTargetPos and the padding after m_bNewFleePoint are
    // left as whatever the allocation contained (quirk,
    // TERAMATI). The timer is started with duration fleeTime
    // unless fleeTime == -1.
    CTaskComplexFleePoint(const CVector& fleePos, bool scream,
                          float safeDistance, int32 fleeTime);
    // 0x625130 (C1/C2)
    ~CTaskComplexFleePoint() override; // 0x6251C8 / D0 0x6251CC

    CTask* Clone() const override;      // 0x627CD4, fresh timer
    int32 GetTaskType() const override; // 0x627D78, returns 908
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6251F0
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6255CC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x625224
    CTask* ControlSubTask(CPed* ped) override;        // 0x6258E8

    CTask* CreateSubTask(int32 type); // 0x625368
    // Writes m_vTargetPos: a point 3..6 units from the ped
    // along the normalised ped-minus-flee direction rotated
    // by a random theta in [-0.33, 0.33]. The y component
    // reuses cos*dx - sin*dy instead of a true rotation
    // (quirk, TERAMATI). Access level INFERENSI.
    void ComputeTargetPoint(const CPed* ped); // 0x6254AC
    // Exact float compares: an unchanged pos+distance only
    // updates m_bScream; otherwise m_bNewFleePoint is set.
    void SetFleePosition(const CVector& fleePos, float safeDistance,
                         bool scream); // 0x625B28

public: // private in the original (INFERENSI)
    union { CVector m_vFleePos; };   // 0x18
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vTargetPos untouched in the ctor.
    union { CVector m_vTargetPos; }; // 0x24
    int32 m_iFleeTime;               // 0x30
    CTaskTimer m_timer;              // 0x34
    float m_fSafeDistance;           // 0x40
    bool m_bScream;                  // 0x44
    bool m_bNewFleePoint;            // 0x45
    uint8 m_pad46[2];                // 0x46, untouched by ctor
};
VALIDATE_SIZE(CTaskComplexFleePoint, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFleePoint, m_vFleePos, 0x18);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_vTargetPos, 0x24);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_iFleeTime, 0x30);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_timer, 0x34);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_fSafeDistance, 0x40);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_bScream, 0x44);
VALIDATE_OFFSET(CTaskComplexFleePoint, m_bNewFleePoint, 0x45);
#pragma GCC diagnostic pop
