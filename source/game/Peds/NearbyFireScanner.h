#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer (canonical)

// CNearbyFireScanner -- original decl Peds/PedIntelligence.h:729
// (DWARF, byte_size 0x0C), body in Peds/PedIntelligence.cpp. The
// single ledger row is reimplemented in NearbyFireScanner.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// It lives inside CEventScanner at +0x124 (DWARF/EventScanner.h).
// Integration conflict (do not edit that file from here; dedupe
// when integrating): EventScanner.h carries a layout-only
// stand-in definition of this class -- delete it and include
// this header instead; do not include both in one TU.
// CTaskTimer comes from TaskComplexFollowNodeRoute.h (canonical,
// as in AttractorScanner.h); TaskManager.h cannot join that TU
// (duplicate CTaskComplex), so the task-manager calls are
// asm-labelled externals in the .cpp.
//
// The ctor (decl 737), dtor (738) and GetTimer (741) have no
// ledger symbol (inline-only, TERAMATI); they are inline here
// too. The ctor zeroes start/duration/active/stopped and leaves
// the timer tail padding untouched (TERAMATI from the inlined
// zeroing in CEventScanner's ctor); dtor is empty and GetTimer
// returns &m_timer (INFERENSI). The three static constants
// (decl 733-735) live in .rodata at 0x75D7A0/0x75D7A4/0x75D7A8
// with values 100 / 20.0f / 4.0f (TERAMATI); they are declared
// but not defined here (the scan folds 100, 20^2 and 4^2 in as
// literals, TERAMATI), so this TU emits only the one ledger
// function.

class CPed;

class CNearbyFireScanner {
public:
    static const int32 ms_iLatencyPeriod;              // 100
    static const float ms_fNearbyFireRange;            // 20.0f
    static const float ms_fPotentialWalkIntoFireRange; // 4.0f

    CTaskTimer m_timer; // 0x00

    CNearbyFireScanner() {
        m_timer.m_iStartTime = 0;
        m_timer.m_iDuration = 0;
        m_timer.m_bIsActive = 0;
        m_timer.m_bIsStopped = 0;
    }
    ~CNearbyFireScanner() {}

    // 0x5B91AC. Timer-gated (100 ms latency, unsigned expiry):
    // queues CEventFireNearby when the nearest fire is within
    // |dz| < 2 and 20 units, then CEventPotentialWalkIntoFire
    // when it is within |dz| < 2 and 4 units, the active task
    // is not WalkRoundFire (type 514) and the simplest active
    // task is a go-to task. Quirks TERAMATI: with no fire found
    // the dz/distance registers are still read (uninitialised)
    // before the null-fire check, and the go-to move state is
    // sampled before the fire search, defaulting to 1.
    void ScanForNearbyFires(const CPed& ped);

    CTaskTimer* GetTimer() { return &m_timer; }
};

VALIDATE_SIZE(CNearbyFireScanner, 0xC);
VALIDATE_OFFSET(CNearbyFireScanner, m_timer, 0x0);
