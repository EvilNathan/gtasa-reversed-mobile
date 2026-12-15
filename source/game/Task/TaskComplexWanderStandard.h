#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander, CTaskTimer
                               // (via TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderStandard — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1130, size 0x48). All 11 ledger
// symbols reimplemented in TaskComplexWanderStandard.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Wander type 0 (WANDER_TYPE_STANDARD); task type stays 912
// from CTaskComplexWander. The ctor (int32, uint8, bool) is
// inlined at every call site in the locked build (no ledger
// symbol, TERAMATI), so it is inline here too. Quirks kept:
// Clone does not copy the nodes, target radius (back to 0.5),
// timer or scan time (fresh ctor state); the ctor leaves the
// timer pad bytes at 0x3E..0x3F and 0x44..0x47 as whatever the
// allocation contained; ScanForEffects is empty;
// SetNextMinScanTime writes through the ped's active task
// (re-fetched, unchecked) when its type and wander type match
// this task's, not necessarily through `this`.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexWander.h declares an explicit m_pad31[7], so
//   its non-virtual size is 0x38 and m_timer cannot be a real
//   member here without landing at 0x38 instead of the
//   original 0x34 (which reuses the base tail padding). The
//   own members are reached through the overlay layout below;
//   dedupe: drop m_pad31 from TaskComplexWander.h and declare
//   m_timer/m_iMinNextScanTime normally (WanderCop's first
//   member stays at 0x38 by pointer alignment).
// - TaskComplexWander.cpp, TaskComplexPartner.cpp and
//   TaskComplexBeInCouple.cpp construct this class inline with
//   a weak extern reference to its vtable; replace those with
//   this header at dedupe. tests/collision_stubs.cpp carries
//   weak inert stubs for SetNextScanTime/ms_iScanFreeTime and
//   tests/test_task_complex_partner.cpp stubs both; the real
//   definitions here must win at dedupe.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names.

class CPed;

// Overlay of the own members (see conflict note above);
// validates the DWARF offsets.
struct CTaskComplexWanderStandardTail {
    uint8 m_pad00[0x34];
    CTaskTimer m_timer;       // 0x34
    int32 m_iMinNextScanTime; // 0x40
    uint8 m_pad44[4];         // 0x44
};
VALIDATE_SIZE(CTaskComplexWanderStandardTail, 0x48);
VALIDATE_OFFSET(CTaskComplexWanderStandardTail, m_timer, 0x34);
VALIDATE_OFFSET(CTaskComplexWanderStandardTail,
                m_iMinNextScanTime, 0x40);

class CTaskComplexWanderStandard : public CTaskComplexWander {
public:
    static const int32 ms_iScanPeriod;       // 0x760A68, 50
    static const float ms_fChatRange;        // 0x760A6C, 10
    static const float ms_fSexyVehicleRange; // 0x760A70, 5
    static const int32 ms_iScanFreeTime;     // 0x760A74, 100000

    // Inlined everywhere in the original (TaskGoTo.h:1140):
    // wander base with radius 0.5, then the timer and the scan
    // time zeroed (pad bytes untouched, quirk).
    CTaskComplexWanderStandard(int32 moveState, uint8 dir,
                               bool sensibly)
        : CTaskComplexWander(moveState, dir, sensibly,
                             ms_fTargetRadius) {
        auto* tail =
            reinterpret_cast<CTaskComplexWanderStandardTail*>(
                this);
        tail->m_timer.m_iStartTime = 0;
        tail->m_timer.m_iDuration = 0;
        tail->m_timer.m_bIsActive = 0;
        tail->m_timer.m_bIsStopped = 0;
        tail->m_iMinNextScanTime = 0;
    }
    ~CTaskComplexWanderStandard() override; // D0 0x63E540

    CTask* Clone() const override;         // 0x63E564
    int32 GetWanderType() const override;  // 0x63E5F4, 0
    void ScanForStuff(CPed* ped) override; // 0x63971C
    void SetNextScanTime(int32 time);      // 0x63A1CC

public: // protected in the original (DWARF)
    void ScanForEffects(CPed* ped);      // 0x63A074, empty
    bool LookForChatPartners(CPed* ped); // 0x6399EC
    bool LookForSexyCars(CPed* ped);     // 0x639E68
    bool LookForGangMembers(CPed* ped);  // 0x6397DC
    bool WillChat(const CPed& ped1,
                  const CPed& ped2) const; // 0x63A078
    void SetNextMinScanTime(CPed* ped);    // 0x63A110

    // CTaskTimer m_timer;       // 0x34, overlay above
    // int32 m_iMinNextScanTime; // 0x40, overlay above
    uint8 m_pad38[0x10]; // 0x38..0x47 (timer tail + scan time)
};
VALIDATE_SIZE(CTaskComplexWanderStandard, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWanderStandard, m_pad38, 0x38);
#pragma GCC diagnostic pop
