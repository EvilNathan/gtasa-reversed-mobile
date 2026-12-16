#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleSay — original in Task/TaskSecondary.cpp (DWARF decl
// Task/TaskSecondary.h:81, size 0x28). All 7 ledger symbols
// reimplemented in TaskSimpleSay.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 301 (0x12D). The ctor (const int, const int) has no
// out-of-line symbol in the target — it is inlined at every call
// site (Clone/CreateTask included, TERAMATI) — so it is defined
// inline here, matching the original header. ProcessPed arms
// m_timer on first run (duration = m_iSayDuration), calls
// CPed::Say every run, and returns true once the timer is out of
// time (unsigned comparison, TERAMATI). MakeAbortable always
// returns true. Clone copies id/duration but resets the timer
// (quirk kept). Serialize writes type, m_iSayID, m_iSayDuration.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent are
//   forward-declared only; externals are reached via asm labels
//   with the original mangled names.
// - CTaskTimer is also defined in TaskSimpleInAir.h,
//   TaskSimpleCarDrive.h, TaskComplexFollowNodeRoute.h and
//   Events/EventHandler.h (same DWARF layout); including two of
//   those headers in one TU redefines it — keep one canonical
//   definition at dedupe.
// - EventHandler.cpp builds this task inline by raw offset and
//   references its vtable via an asm label; Task.cpp declares
//   CreateTask via an asm label. Point both at this header when
//   integrating.
// - UseDataFence is declared bool in Core/GenericGameStorage.cpp
//   but uint8 in the .cpp here, because CreateTask saves and
//   restores the whole byte (TERAMATI); same size/ABI either way.

// CTaskTimer (DWARF Task/TaskTimer.h:7, size 0x0C). The flag
// members are uint8 in DWARF, not bool (TERAMATI). Its methods
// were inlined at every call site in this class; the .cpp
// replicates the inlined arithmetic.
class CTaskTimer {
public:
    int32 m_iStartTime; // 0x00
    int32 m_iDuration;  // 0x04
    uint8 m_bIsActive;  // 0x08
    uint8 m_bIsStopped; // 0x09
    uint8 m_pad[2];     // 0x0A
};
VALIDATE_SIZE(CTaskTimer, 0xC);
VALIDATE_OFFSET(CTaskTimer, m_iStartTime, 0x0);
VALIDATE_OFFSET(CTaskTimer, m_iDuration, 0x4);
VALIDATE_OFFSET(CTaskTimer, m_bIsActive, 0x8);
VALIDATE_OFFSET(CTaskTimer, m_bIsStopped, 0x9);

class CTaskSimpleSay : public CTaskSimple {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row). Only the timer's start/duration/flags are
    // zeroed; the padding bytes at 0x22..0x27 are left untouched
    // (TERAMATI: one 8-byte store at 0x18, one 2-byte store at
    // 0x20).
    CTaskSimpleSay(const int32 sayID, const int32 sayDuration)
        : m_iSayID(sayID), m_iSayDuration(sayDuration) {
        m_timer.m_iStartTime = 0;
        m_timer.m_iDuration = 0;
        m_timer.m_bIsActive = 0;
        m_timer.m_bIsStopped = 0;
    }
    ~CTaskSimpleSay() override; // D0 0x424A48

    CTask* Clone() const override;      // 0x424A6C, timer reset
    int32 GetTaskType() const override; // 0x424AC4, returns 301
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x424ACC
    void Serialize() override;                        // 0x424AD4
    bool ProcessPed(CPed* ped) override;              // 0x424BD8

    static CTask* CreateTask(); // 0x5859E0

public: // access in the original BELUM TERBUKTI (DWARF members
        // carry no accessibility; public here for the host tests)
    int32 m_iSayID;       // 0x10
    int32 m_iSayDuration; // 0x14
    CTaskTimer m_timer;   // 0x18
    uint8 m_pad24[4];     // 0x24
};
VALIDATE_SIZE(CTaskSimpleSay, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSay, m_iSayID, 0x10);
VALIDATE_OFFSET(CTaskSimpleSay, m_iSayDuration, 0x14);
VALIDATE_OFFSET(CTaskSimpleSay, m_timer, 0x18);
#pragma GCC diagnostic pop
