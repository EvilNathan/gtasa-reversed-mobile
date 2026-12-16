#pragma once

#include "../../core/Types.h"
#include "PedIntelligence.h" // canonical CPedIntelligence, CPed fwd

// CMentalState — original in Peds/PedIntelligence.h (DWARF
// decl PedIntelligence.h:753, byte_size 0x1C), body in
// Peds/PedIntelligence.cpp. The single ledger symbol
// Process (0x5BB054, 416 bytes) is reimplemented in
// MentalState.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares a constructor (h:776), destructor
// (h:783) and IncrementAnger(const int) (h:787) with no
// ledger symbols in the locked build (inlined in the
// original, INFERENSI; CPedIntelligence's ctor writes the
// anger byte/timer fields inline, TERAMATI in
// PedIntelligence.cpp). They are not declared here: only
// Process is in scope for this batch, and declaring an
// undefined constructor would break value-initialisation
// of the layout-exact struct.
//
// Quirks kept (TERAMATI, see MentalState.cpp): Process
// never reads or writes m_angerTimer or m_bInCarLastTime;
// the health/car-health threshold comparisons use the
// full int32 truncation of the float health, while the
// stored m_iHealth/m_iCarHealth are truncated again to
// uint16 (so negative health wraps in storage yet compares
// as a huge unsigned value and raises no event); the
// bInVehicle flag is re-read only when a vehicle pointer
// exists, so bInVehicle with a null vehicle still takes
// the in-car branch with the stale m_iCarHealth.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - PedIntelligence.h carries CMentalState as an opaque
//   uint8[0x20] block at +0x2B0 (the real size is 0x1C;
//   the extra 4 bytes are tail padding before
//   CEventScanner at +0x2D0). Replace the block with this
//   class when integrating; Ped.h's stand-in
//   CPedIntelligence has the same opaque tail.
// - m_angerTimer is CTaskTimer in DWARF (size 0x0C) but
//   there is no canonical CTaskTimer header yet (local
//   copies live in several Task/*.h headers), so it is an
//   opaque byte block here rather than another duplicate
//   definition.
// - EventScanner.cpp reaches Process through an asm-label
//   external and tests/collision_stubs.cpp carries a weak
//   stub for it; the strong definition here wins.

class CMentalState {
public:
    uint8 m_iAngerAtPlayer;     // 0x00
    uint8 m_iLastAngerAtPlayer; // 0x01
    uint8 m_pad02[2];           // 0x02
    uint8 m_angerTimer[0xC];    // 0x04 CTaskTimer (opaque)
    uint16 m_iHealth;           // 0x10
    uint16 m_iLastHealth;       // 0x12
    uint16 m_iCarHealth;        // 0x14
    uint16 m_iLastCarHealth;    // 0x16
    uint8 m_bInCarLastTime;     // 0x18
    uint8 m_pad19[3];           // 0x19

    // 0x5BB054. Samples ped/vehicle health, raises
    // health-low / anger events on threshold crossings
    // into the ped intelligence event group, then copies
    // current values over the "last" fields.
    void Process(const CPed& ped);
};

VALIDATE_SIZE(CMentalState, 0x1C);
VALIDATE_OFFSET(CMentalState, m_iAngerAtPlayer, 0x0);
VALIDATE_OFFSET(CMentalState, m_iLastAngerAtPlayer, 0x1);
VALIDATE_OFFSET(CMentalState, m_angerTimer, 0x4);
VALIDATE_OFFSET(CMentalState, m_iHealth, 0x10);
VALIDATE_OFFSET(CMentalState, m_iLastHealth, 0x12);
VALIDATE_OFFSET(CMentalState, m_iCarHealth, 0x14);
VALIDATE_OFFSET(CMentalState, m_iLastCarHealth, 0x16);
VALIDATE_OFFSET(CMentalState, m_bInCarLastTime, 0x18);
