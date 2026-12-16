#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CSexyPedScanner -- original decl Peds/PedIntelligence.h:634
// (DWARF, size 0xC), bodies in Peds/PedIntelligence.cpp. Both
// ledger rows are reimplemented in SexyPedScanner.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The scanner is timer-gated (500 ms period): on expiry it
// looks among the supplied entities for the nearest
// PEDTYPE_CIVFEMALE ped whose CPedStats sexiness exceeds the
// scanning ped's, in front of it and with clear line of sight,
// and queues a CEventSexyPed on the scanning ped (then the
// timer restarts with 3000 ms). It lives inside CEventScanner
// at +0x118 in the original (TERAMATI from EventScanner.h).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - EventScanner.h carries a layout-only CSexyPedScanner
//   stand-in (same 0xC / m_timer layout) and EventScanner.cpp
//   reaches ScanForSexyPedEvents through an asm-labelled
//   external; delete the stand-in and include this header.
//   tests/collision_stubs.cpp and tests/test_event_scanner.cpp
//   likewise stub/reference the scan symbol.
// - CTaskTimer comes from Task/TaskComplexFollowNodeRoute.h
//   (as in PedAcquaintanceScanner.h); TaskSimpleCarDrive.h /
//   TaskSimpleInAir.h / TaskSimpleSay.h carry duplicates and
//   Events/EventHandler.h carries a 0x10-sized variant -- do
//   not include those in the same TU.
// - CPed/CEntity are forward-declared only; Ped.h cannot be
//   included (stand-in CPedIntelligence), so the .cpp reaches
//   ped fields by raw offset (each offset noted there) and
//   CWorld::GetIsLineOfSightClear through an asm-labelled
//   external with the original mangled name.
// - The DWARF inline-only ctor (decl line 642) and any other
//   inline members emitted no ledger symbol and are not
//   declared here; their exact bodies are BELUM TERBUKTI from
//   this batch (EventScanner's ctor zeroing m_timer field by
//   field is TERAMATI in EventScanner.cpp).
// - DWARF accessibility of m_timer / the methods is not
//   pinned here; everything is public for the host tests.
//   Access does not affect ABI/mangling.

class CPed;
class CEntity;

class CSexyPedScanner {
public:
    CTaskTimer m_timer; // 0x00

    // 0x5B8C4C. True when CharCreatedBy == 2 (mission ped,
    // name INFERENSI) regardless of vehicle state; otherwise
    // true only when the ped is not in a vehicle (flags byte
    // +0x585 bit0, INFERENSI bInVehicle). `this` is never read
    // (TERAMATI).
    bool IsScanPermitted(const CPed& ped) const;

    // 0x5B8C70. Timer gate first (an inactive or stopped
    // timer is (re)started and the scan is skipped until
    // expiry, quirk TERAMATI); on expiry the timer restarts
    // with 500 ms before the permitted/count checks, so a
    // rejected scan still consumes the period (quirk
    // TERAMATI). See the .cpp for the candidate filters and
    // the interesting-event / latency quirks.
    void ScanForSexyPedEvents(const CPed& ped, CEntity** entities,
                              int32 maxEntities);
};

VALIDATE_SIZE(CSexyPedScanner, 0xC);
VALIDATE_OFFSET(CSexyPedScanner, m_timer, 0x0);
