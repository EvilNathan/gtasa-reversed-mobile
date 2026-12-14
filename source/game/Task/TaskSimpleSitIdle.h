#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer; CTask/
                                        // CTaskSimple via
                                        // TaskAttack.h

// CTaskSimpleSitIdle — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:940, size 0x30). All 13 ledger symbols
// reimplemented in TaskSimpleSitIdle.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 221. Quirks kept (TERAMATI): the ctor never writes
// m_bIsFinished (0x11) or the padding at 0x12..0x13/0x2A..0x2F,
// and nothing in this class ever reads m_bIsFinished;
// StartAnim blends with delta 256.0f (instant, unlike
// SitDown/StandUp's 4.0f); MakeAbortable with priority != 2
// only re-arms the timer to -1 and returns false, so the task
// then ends via the timer path in ProcessPed.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskTimer comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskSimpleCarDrive.h must not be
//   included in the same TU); CTask/CTaskSimple from
//   TaskAttack.h.
// - CPed/CEvent/CAnimBlendAssociation are forward-declared
//   only; the .cpp reaches their fields by raw offset (each
//   offset noted). Externals are reached via asm labels with
//   the original mangled names.

class CTaskSimpleSitIdle : public CTaskSimple {
public:
    uint8 m_sitOnStep;    // 0x10 bool8 (DWARF)
    bool m_bIsFinished;   // 0x11, never written/read here
    uint8 m_pad12[2];     // 0x12
    int32 m_iDuration;    // 0x14
    CAnimBlendAssociation* m_pAnim; // 0x18
    CTaskTimer m_timer;   // 0x20

    CTaskSimpleSitIdle(int32 duration, uint8 sitOnStep);
    // 0x5F19CC (C1/C2)
    ~CTaskSimpleSitIdle() override; // 0x5F1A1C / D0 0x5F1A20

    CTask* Clone() const override;      // 0x5FB350
    int32 GetTaskType() const override; // 0x5FB3B0, returns 221
    // Priority 2: kill the anim (blend delta -1000, default
    // finish callback), abort any IK look, return true. Any
    // other priority: SetTimer(-1), return false (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F1A64
    bool ProcessPed(CPed* ped) override;              // 0x5F1B0C
    void Serialize() override;                        // 0x5FB3B8

    static CTask* CreateTask(); // 0x584DF4

    // m_iDuration = duration and the timer restarts from now
    // with that duration (m_bIsStopped untouched, TERAMATI).
    void SetTimer(int32 duration); // 0x5F1A44
    // Restarts the timer from m_iDuration, blends the sit-idle
    // anim (group 0x35/anim 0x136 on a step, group 0/anim 0x96
    // otherwise; names INFERENSI) and randomises the anim
    // speed field at +0x3C to 0.9 + 0.6 * rand/2^31.
    void StartAnim(CPed* ped); // 0x5F1F34
};
VALIDATE_SIZE(CTaskSimpleSitIdle, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSitIdle, m_sitOnStep, 0x10);
VALIDATE_OFFSET(CTaskSimpleSitIdle, m_bIsFinished, 0x11);
VALIDATE_OFFSET(CTaskSimpleSitIdle, m_iDuration, 0x14);
VALIDATE_OFFSET(CTaskSimpleSitIdle, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleSitIdle, m_timer, 0x20);
#pragma GCC diagnostic pop
