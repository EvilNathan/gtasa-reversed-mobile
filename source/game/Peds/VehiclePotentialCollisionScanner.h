#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CVehiclePotentialCollisionScanner -- original decl
// Peds/PedIntelligence.h:267 (DWARF, size 0xC), body in
// Peds/PedIntelligence.cpp. The single ledger row is
// reimplemented in VehiclePotentialCollisionScanner.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Timer-gated (ms_iPeriod): when the gate opens and the
// ped's simplest active task is a go-to task, the vehicle
// scanner's closest vehicle is tested: the ped's projection
// on the vehicle's forward axis must fall within the
// collision box (extended by ms_fMinIntersectionLength at
// both ends), the ped must be within ms_fVehicleAvoidDistance
// (twice that for vehicle type 6; the factor is INFERENSI,
// the 10.0 literal is TERAMATI) unless it has just left a
// car, and the line of sight to the go-to target must be
// blocked by that vehicle with an intersection longer than
// ms_fMinIntersectionLength. Then a
// CEventPotentialWalkIntoVehicle is queued.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - EventScanner.h carries a layout-only stand-in of this
//   class (m_timer only) inside CEventScanner at +0x04;
//   delete it and include this header when integrating.
//   EventScanner.cpp reaches the scan through an
//   asm-labelled external; the definition lives here now.
// - Events/EventHandler.cpp and Vehicles/CarCtrl.cpp reach
//   ms_fVehicleThreatMultiplier / ms_fMinAvoidScaredSpeed /
//   ms_fMinAvoidSpeed through asm-labelled externals; the
//   definitions live here now. tests/collision_stubs.cpp
//   carries weak stubs of ms_fMinAvoidSpeed and of the scan
//   function, which the real definitions supersede.
// - CTaskTimer comes from Task/TaskComplexFollowNodeRoute.h
//   (as in AttractorScanner.h /
//   ObjectPotentialCollisionScanner.h); other headers carry
//   duplicates -- do not include those in the same TU.
// - The DWARF inline-only ctor (decl line 283) emitted no
//   ledger symbol and is not declared here; its exact body
//   (and any dtor/GetTimer) is BELUM TERBUKTI from this
//   batch. There is no vtable/typeinfo symbol for this
//   class in the locked build (TERAMATI via nm).
// - DWARF gives no accessibility for m_timer (private by
//   default); it is public here for the host tests. Access
//   does not affect ABI/mangling. CPed/CEntity are
//   forward-declared only; the .cpp reaches fields by raw
//   offset (each offset noted there).

class CPed;
class CEntity;

class CVehiclePotentialCollisionScanner {
public:
    // Statics (public const; values TERAMATI from .rodata of
    // the locked build, in address order).
    static const float ms_fVehiclePotentialRunOverDistance; // 0x75D754, 4
    static const float ms_fVehicleThreatMultiplier;         // 0x75D758, 2
    static const float ms_fMinAvoidSpeed;                   // 0x75D75C, 0.05f
    static const float ms_fMinAvoidScaredSpeed;             // 0x75D760, 0.3f
    static const float ms_fSlowDiveDist;                    // 0x75D764, -0.5f
    static const float ms_fFastDiveDist;                    // 0x75D768, 0.1f
    static const float ms_fVehicleAvoidDistance;            // 0x75D76C, 5
    static const float ms_fMinIntersectionLength;           // 0x75D770, 0.5f
    static const int32 ms_iPeriod;                          // 0x75D774, 500

    CTaskTimer m_timer; // 0x00

    // 0x5B77E0 (680 bytes). Quirks TERAMATI: the entities
    // array and count arguments are never read -- the
    // vehicle tested is the ped intelligence vehicle
    // scanner's closest entity instead; the timer is
    // (re)started before the expiry test, so a fresh or
    // stopped timer never scans on that call; the vehicle's
    // matrix pointer is dereferenced with no null check
    // (unlike the ped position, which falls back to the
    // placement); the simplest active task is fetched and
    // IsGoToTask tested a second time to obtain the move
    // state, defaulting to 1; bHasJustLeftCar skips the
    // distance test entirely.
    void ScanForVehiclePotentialCollisionEvents(
        const CPed& ped, CEntity** entities, int count);
};

VALIDATE_SIZE(CVehiclePotentialCollisionScanner, 0xC);
VALIDATE_OFFSET(CVehiclePotentialCollisionScanner, m_timer, 0x0);
