#pragma once

#include "../../core/Types.h"
#include "AttractorScanner.h" // CAttractorScanner, CTaskTimer (canonical)

// CEventScanner -- original in Peds/PedIntelligence.cpp (DWARF
// decl PedIntelligence.h:839, size 0x130). All 7 ledger rows
// (5 unique bodies; C1/C2 ctor and D1/D2 dtor share bodies) are
// reimplemented in EventScanner.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF): m_startTime +0x00, then the sub-scanners
// vehicle +0x04, object +0x10, attractor +0x20 (0xE8),
// acquaintance +0x108, sexy-ped +0x118, nearby-fire +0x124.
// It lives inside CPedIntelligence at +0x2D0 in the original.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - The five unreversed sub-scanners below are layout-only
//   definitions (DWARF member order/sizes); their methods are
//   reached through asm-labelled externals in the .cpp. When
//   those classes are reversed, delete these stand-ins and
//   include their headers. CAttractorScanner is the canonical
//   reversed header.
// - CPedIntelligence.h / Ped.h carry this scanner as an opaque
//   0x130 byte block; replace with CEventScanner when
//   integrating. CPed is forward-declared here and its fields
//   are reached by raw offset in the .cpp (each offset noted),
//   because Ped.h carries a stand-in CPedIntelligence.
// - Event classes are not included (EventDamage.h carries a
//   duplicate CEvent); stack events are built through
//   asm-labelled ctor/dtor externals, exactly as the original
//   calls them, including the inlined CEventOnFire /
//   CEventEscalator constructions (base CEvent C2 + vtable
//   overwrite, TERAMATI).

class CPed;

// Layout-only stand-ins for unreversed sub-scanners (DWARF
// PedIntelligence.h:267/333/766/800/814 approx.; only m_timer,
// plus the acquaintance activation bools, are data members).
class CVehiclePotentialCollisionScanner {
public:
    CTaskTimer m_timer; // 0x00
};
VALIDATE_SIZE(CVehiclePotentialCollisionScanner, 0xC);
VALIDATE_OFFSET(CVehiclePotentialCollisionScanner, m_timer, 0x0);

class CObjectPotentialCollisionScanner {
public:
    CTaskTimer m_timer; // 0x00
};
VALIDATE_SIZE(CObjectPotentialCollisionScanner, 0xC);
VALIDATE_OFFSET(CObjectPotentialCollisionScanner, m_timer, 0x0);

class CPedAcquaintanceScanner {
public:
    CTaskTimer m_timer;                    // 0x00
    bool m_bActivatedEverywhere;           // 0x0C
    bool m_bActivatedInVehicle;            // 0x0D
    bool m_bActivatedDuringScriptCommands; // 0x0E
    uint8 m_pad0F;                         // 0x0F (untouched by ctor)
};
VALIDATE_SIZE(CPedAcquaintanceScanner, 0x10);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_timer, 0x0);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_bActivatedEverywhere, 0xC);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_bActivatedInVehicle, 0xD);
VALIDATE_OFFSET(CPedAcquaintanceScanner,
                m_bActivatedDuringScriptCommands, 0xE);

class CSexyPedScanner {
public:
    CTaskTimer m_timer; // 0x00
};
VALIDATE_SIZE(CSexyPedScanner, 0xC);
VALIDATE_OFFSET(CSexyPedScanner, m_timer, 0x0);

class CNearbyFireScanner {
public:
    CTaskTimer m_timer; // 0x00
};
VALIDATE_SIZE(CNearbyFireScanner, 0xC);
VALIDATE_OFFSET(CNearbyFireScanner, m_timer, 0x0);

class CEventScanner {
public:
    // Static (DWARF decl line 865, public; .bss 0xC8C350 in the
    // locked build, so zero-initialised). Defined in
    // EventScanner.cpp.
    static uint32 m_sDeadPedWalkingTimer;

    int32 m_startTime; // 0x00
    CVehiclePotentialCollisionScanner
        m_vehicleCollisionScanner; // 0x04
    CObjectPotentialCollisionScanner
        m_objectCollisionScanner; // 0x10
    uint8 m_pad1C[4];             // 0x1C (untouched by ctor)
    CAttractorScanner m_attractorScanner;     // 0x20
    CPedAcquaintanceScanner m_acquaintanceScanner; // 0x108
    CSexyPedScanner m_sexyPedScanner;              // 0x118
    CNearbyFireScanner m_fireScanner;              // 0x124

    CEventScanner();  // 0x5BBE5C C1/C2
    ~CEventScanner(); // 0x5BBF58 D1/D2, empty (ret)

    // 0x5BBF94. Gated on CTimer > m_startTime (unsigned);
    // runs every sub-scanner plus the in-air / on-fire /
    // area-code / escalator / entered-my-vehicle /
    // dead-ped-walking event checks, in that order.
    void ScanForEvents(CPed& ped);

    // 0x5BBF5C. Quirk TERAMATI: a non-zero argument returns
    // immediately; with zero it restarts the vehicle scanner
    // timer (duration -1) only if it was already active, then
    // tail-calls the vehicle scan.
    void ScanForEventsNow(const CPed& ped, const int arg);

    // 0x5BC4B8. Quirk TERAMATI: only the attractor scanner's
    // entities/effects/distances are reset (its Clear inlined);
    // m_startTime and every other sub-scanner survive.
    void Clear();
};

VALIDATE_SIZE(CEventScanner, 0x130);
VALIDATE_OFFSET(CEventScanner, m_startTime, 0x0);
VALIDATE_OFFSET(CEventScanner, m_vehicleCollisionScanner, 0x4);
VALIDATE_OFFSET(CEventScanner, m_objectCollisionScanner, 0x10);
VALIDATE_OFFSET(CEventScanner, m_attractorScanner, 0x20);
VALIDATE_OFFSET(CEventScanner, m_acquaintanceScanner, 0x108);
VALIDATE_OFFSET(CEventScanner, m_sexyPedScanner, 0x118);
VALIDATE_OFFSET(CEventScanner, m_fireScanner, 0x124);
