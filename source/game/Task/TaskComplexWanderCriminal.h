#pragma once

#include <cstring>

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander, CTaskTimer
                               // (via TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderCriminal — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1242, size 0x48). All 5 ledger
// symbols reimplemented in TaskComplexWanderCriminal.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Wander type 3 (WANDER_TYPE_CRIMINAL); task type stays 912
// from CTaskComplexWander. The ctor (int32, uint8, bool) is
// inlined at every call site in the locked build (no ledger
// symbol, DWARF C2Eihb inlined, TERAMATI), so it is inline
// here too. Quirks kept: Clone does not copy the nodes, target
// radius (back to 0.5), timer or scan time (fresh ctor state);
// the ctor leaves the timer pad bytes at 0x3E..0x3F and
// 0x44..0x47 as whatever the allocation contained; the first
// ScanForStuff arms m_iMinNextStealCarScanTime to now plus a
// random delay under ms_iStealCarScanFreeTime; LookForCarsTo-
// Steal pushes that time out by the full free time whenever a
// stealable car is found, even when the 0.2 probability gate
// then suppresses the event. The original D1 slot points at
// the empty CTaskComplexWander D2 (ICF, TERAMATI vtable); D0
// calls CTaskComplex::~CTaskComplex directly, skipping the
// empty Wander dtor — the defaulted dtor here is equivalent.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexWander.h declares an explicit m_pad31[7], so
//   its non-virtual size is 0x38 and m_timer cannot be a real
//   member here without landing at 0x38 instead of the
//   original 0x34 (which reuses the base tail padding). The
//   own members are reached through the overlay layout below;
//   dedupe: drop m_pad31 from TaskComplexWander.h and declare
//   m_timer/m_iMinNextStealCarScanTime normally (same fix as
//   TaskComplexWanderStandard/Gang).
// - TaskComplexWander.cpp and Peds/Population.cpp construct
//   this class inline with a weak extern reference to its
//   vtable, and Population.cpp carries a local stand-in named
//   CTaskComplexWanderCriminal; replace those with this header
//   at dedupe.
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CPed;

// Overlay of the own members (see conflict note above);
// validates the DWARF offsets.
struct CTaskComplexWanderCriminalTail {
    uint8 m_pad00[0x34];
    CTaskTimer m_timer;             // 0x34
    int32 m_iMinNextStealCarScanTime; // 0x40
    uint8 m_pad44[4];               // 0x44
};
VALIDATE_SIZE(CTaskComplexWanderCriminalTail, 0x48);
VALIDATE_OFFSET(CTaskComplexWanderCriminalTail, m_timer, 0x34);
VALIDATE_OFFSET(CTaskComplexWanderCriminalTail,
                m_iMinNextStealCarScanTime, 0x40);

class CTaskComplexWanderCriminal : public CTaskComplexWander {
public:
    static const int32 ms_iScanPeriod; // 0x760A90, 50
    static const int32 ms_iStealCarScanFreeTime; // 0x760A94,
                                                 // 30000

    // Inlined everywhere in the original (TaskGoTo.h:1249):
    // wander base with radius 0.5, then the timer and the
    // scan time zeroed (pad bytes untouched, quirk).
    CTaskComplexWanderCriminal(int32 moveState, uint8 dir,
                               bool sensibly)
        : CTaskComplexWander(moveState, dir, sensibly,
                             ms_fTargetRadius) {
        // Exact zeroed ranges of the original (m_timer at
        // 0x34..0x3D, scan time at 0x40..0x43); memset keeps
        // the pad bytes at 0x3E..0x3F/0x44..0x47 untouched
        // even under optimisation.
        uint8* bytes = reinterpret_cast<uint8*>(this);
        std::memset(bytes + 0x34, 0, 0xA);
        std::memset(bytes + 0x40, 0, 4);
    }
    ~CTaskComplexWanderCriminal() override; // D0 0x63E6DC

    CTask* Clone() const override;        // 0x63E700
    int32 GetWanderType() const override; // 0x63E790, 3
    void ScanForStuff(CPed* ped) override; // 0x63AAA4

public: // protected in the original (DWARF)
    void LookForCarsToSteal(CPed* ped); // 0x63ABA0

    // CTaskTimer m_timer;             // 0x34, overlay above
    // int32 m_iMinNextStealCarScanTime; // 0x40, overlay
    uint8 m_pad38[0x10]; // 0x38..0x47 (timer tail + scan time)
};
VALIDATE_SIZE(CTaskComplexWanderCriminal, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWanderCriminal, m_pad38, 0x38);
#pragma GCC diagnostic pop
