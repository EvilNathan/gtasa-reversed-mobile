#pragma once

#include "../../core/Types.h"

// CCollisionEventScanner -- original decl Peds/PedIntelligence.h:817
// (DWARF, byte_size 0x01), body in Peds/PedIntelligence.cpp. The
// single ledger row is reimplemented in CollisionEventScanner.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// It lives inside CPedIntelligence at +0x400; the next member is
// at +0x404, so PedIntelligence.h carries it as a 0x4 opaque
// block (alignment padding, TERAMATI). Replace that block with
// this class when integrating; do not duplicate the definition.
//
// The ctor (decl 821), dtor (822) and SetHitByCar (826) have no
// ledger symbol (inline-only, TERAMATI); they are inline here
// too. Their exact bodies are INFERENSI from the one member:
// ctor clears it (CPedIntelligence's ctor inlines that store),
// SetHitByCar sets it, dtor is empty. The two static constants
// (decl 829-830) live in .rodata at 0x75D7AC / 0x75D7B0, both
// 0.0025f (TERAMATI); they are declared but not defined here
// (the scan folds the value in as a literal, TERAMATI), so this
// TU emits only the one ledger function.

class CPed;
class CEventGroup;

class CCollisionEventScanner {
public:
    static const float ms_fMinVelToDamagePedSqr;        // 0.0025f
    static const float ms_fTrailerMinVelToDamagePedSqr; // 0.0025f

    bool m_bAlreadyHitByCar; // 0x00

    CCollisionEventScanner() : m_bAlreadyHitByCar(false) {}
    ~CCollisionEventScanner() {}

    // 0x5BB1F4. Dispatches on the damage entity's type
    // (building / vehicle / ped / object), queues the matching
    // collision event (or applies damage directly on the
    // vehicle/object fast paths), then runs the balaclava
    // bump/door sound check for player peds. Quirk TERAMATI:
    // m_bAlreadyHitByCar is cleared on every exit path, and is
    // only consulted on the vehicle path.
    void ScanForCollisionEvents(CPed& ped, CEventGroup* eventGroup);

    void SetHitByCar() { m_bAlreadyHitByCar = true; }
};

VALIDATE_SIZE(CCollisionEventScanner, 0x1);
VALIDATE_OFFSET(CCollisionEventScanner, m_bAlreadyHitByCar, 0x0);
