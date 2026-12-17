#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander, CTaskTimer
                               // (via TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderCop — original in Task/TaskGoTo.cpp (DWARF
// decl Task/TaskGoTo.h:1179, size 0x70). All 12 ledger symbols
// reimplemented in TaskComplexWanderCop.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Wander type 1 (WANDER_TYPE_COP); task type stays 912 from
// CTaskComplexWander. Subtask type 1103 is the police pursuit
// (CTaskComplexPolicePursuit, created here); 704 leave car and
// 900 go to point come from the wander start shared with
// CreateFirstSubTask/CreateNextSubTask. The ctor
// (int32, uint8) is inlined at every call site in the locked
// build (no ledger symbol, TERAMATI), so it is inline here too.
// Quirks kept: Clone does not copy m_pTaskToPerform/timers/
// scan times/m_pLastPed (fresh ctor state, target radius back
// to 0.5); the ctor leaves the 0x54/0x6C padding as whatever
// the allocation contained;
// CreateNextSubTask/ControlSubTask/ScanForStuff dereference
// m_pSubTask with no null check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Local stand-ins named CTaskComplexWanderCop exist in
//   Peds/Population.cpp (wrong size 0x44 there, TERAMATI) and
//   the vtable is referenced weakly from TaskComplexWander.cpp
//   and Vehicles/Heli.cpp; replace them with this header at
//   dedupe.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CPed;

class CTaskComplexWanderCop : public CTaskComplexWander {
public:
    static const int32 ms_iScanPeriod;          // 0x760A78, 50
    static const float ms_fCriminalRange;       // 0x760A7C, 30
    static const float ms_fHasslePedRange;      // 0x760A80, 10
    static const float ms_fCrimeDetectionRange; // 0x760A84, 20
    static const int32 ms_iCriminalScanFreeTime; // 0x760A88, 30000
    static const int32 ms_iHasslePedFreeTime;    // 0x760A8C, 30000

    // Inlined everywhere in the original (TaskGoTo.h:1190):
    // wander base with sensibly=true, radius 0.5, then the cop
    // fields below zeroed, timer durations included (A/B r9:
    // clone diff @+0x44 proved the original zeroes them).
    CTaskComplexWanderCop(int32 moveState, uint8 dir)
        : CTaskComplexWander(moveState, dir, true,
                             ms_fTargetRadius) {
        m_pTaskToPerform = nullptr;
        m_timer.m_iStartTime = 0;
        m_timer.m_iDuration = 0;
        m_timer.m_bIsActive = 0;
        m_timer.m_bIsStopped = 0;
        m_iMinNextCriminalScanTime = 0;
        m_iMinNextCrimeScanTime = 0;
        m_pLastPed = nullptr;
        m_pursuitWaitTimer.m_iStartTime = 0;
        m_pursuitWaitTimer.m_iDuration = 0;
        m_pursuitWaitTimer.m_bIsActive = 0;
        m_pursuitWaitTimer.m_bIsStopped = 0;
    }
    ~CTaskComplexWanderCop() override; // 0x42DDAC / D0 0x63E5FC

    CTask* Clone() const override;             // 0x63E648
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x63A384
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63A240
    CTask* ControlSubTask(CPed* ped) override;     // 0x63A4D8
    int32 GetWanderType() const override;      // 0x42DEE0, 1
    void ScanForStuff(CPed* ped) override;     // 0x63A614

public: // protected in the original (DWARF)
    void LookForCarAlarms(CPed* ped);      // 0x63A75C
    void LookForStolenCopCars(CPed* ped);  // 0x63A850
    bool LookForCriminals(CPed* ped);      // 0x63A8B0
    bool ShouldPursuePlayer(CPed* ped) const; // 0x63A1D4

    CTask* m_pTaskToPerform;        // 0x38
    CTaskTimer m_timer;             // 0x40
    int32 m_iMinNextCriminalScanTime; // 0x4C
    int32 m_iMinNextCrimeScanTime;    // 0x50
    uint8 m_pad54[4];               // 0x54
    CPed* m_pLastPed;               // 0x58
    CTaskTimer m_pursuitWaitTimer;  // 0x60
    uint8 m_pad6C[4];               // 0x6C
};
VALIDATE_SIZE(CTaskComplexWanderCop, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWanderCop, m_pTaskToPerform, 0x38);
VALIDATE_OFFSET(CTaskComplexWanderCop, m_timer, 0x40);
VALIDATE_OFFSET(CTaskComplexWanderCop,
                m_iMinNextCriminalScanTime, 0x4C);
VALIDATE_OFFSET(CTaskComplexWanderCop, m_iMinNextCrimeScanTime,
                0x50);
VALIDATE_OFFSET(CTaskComplexWanderCop, m_pLastPed, 0x58);
VALIDATE_OFFSET(CTaskComplexWanderCop, m_pursuitWaitTimer, 0x60);
#pragma GCC diagnostic pop
