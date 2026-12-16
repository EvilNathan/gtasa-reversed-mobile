#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CInterestingEvents + TInterestingEvent -- original in
// Peds/PedIntelligence.cpp (DWARF decl PedIntelligence.h:1921,
// size 0x178; TInterestingEvent :1911, size 0x10). All 9 ledger
// rows (7 unique bodies; C1/C2 ctor and D1/D2 dtor share bodies)
// are reimplemented in InterestingEvents.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The idle camera looks at the highest-priority unexpired
// event entity; Add() gates on distance (XY only), behind-
// player and line-of-sight, ScanForNearbyEntities() feeds
// cop/prozzy/criminal/gang/mad-driver events from the repeat
// sectors. Quirks kept (all TERAMATI): Scan checks and Adds to
// the global g_InterestingEvents, not `this` (only the scan
// timing/origin fields of `this` are touched); Invalidate*
// clears m_iStartTime/entity but not m_eType; Add fills an
// empty or ENone slot regardless of the next-accept time.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h carries a stand-in CInterestingEvents
//   (EType fwd + Add) and its own g_InterestingEvents extern;
//   replace with this header. Core/Game.cpp, Core/Cam.cpp,
//   Core/IdleCam.cpp and Events/EventHandler.cpp reach the
//   global/methods through asm-labelled externals; the real
//   definitions here supersede them.
// - The DWARF inline-only accessors IsActive/SetActive(bool),
//   Get/SetIgnoreEventsBehindPlayer(bool) and
//   Get/SetEventRadius(float) emitted no ledger symbol and are
//   not declared here; their exact bodies are BELUM TERBUKTI
//   from this batch (the bit/field they touch is TERAMATI).
// - Members are public here for the host tests (DWARF gives no
//   accessibility for them); access does not affect ABI.

class CEntity;

// DWARF PedIntelligence.h:1911. m_eType is uint32 in DWARF,
// not the EType enum (TERAMATI).
struct TInterestingEvent {
    uint32 m_eType;      // 0x00
    uint32 m_iStartTime; // 0x04
    CEntity* m_pEntity;  // 0x08
};
VALIDATE_SIZE(TInterestingEvent, 0x10);
VALIDATE_OFFSET(TInterestingEvent, m_eType, 0x0);
VALIDATE_OFFSET(TInterestingEvent, m_iStartTime, 0x4);
VALIDATE_OFFSET(TInterestingEvent, m_pEntity, 0x8);

class CInterestingEvents {
public:
    // DWARF PedIntelligence.h:1929, 4 bytes.
    enum EType : int32 {
        ENone = 0,
        EPedsChatting = 1,
        EPedSunbathing = 2,
        EPedUsingAttractor = 3,
        EProzzyNearby = 4,
        ECopNearby = 5,
        ECriminalNearby = 6,
        EGangMemberNearby = 7,
        ESexyCar = 8,
        ESexyPed = 9,
        EPlaneFlyby = 10,
        EPedRevived = 11,
        EEmergencyServicesArrived = 12,
        EPanickedPed = 13,
        EMadDriver = 14,
        EPedRunOver = 15,
        EPedKnockedOffBike = 16,
        ECarCrash = 17,
        ERoadRage = 18,
        EFistFight = 19,
        ECarJacking = 20,
        EHelicopterOverhead = 21,
        EGunshotFired = 22,
        EGangAttackingPed = 23,
        EGangFight = 24,
        ECopKillingCriminal = 25,
        ESwatTeamAbseiling = 26,
        EExplosion = 27,
        EPedGotKilled = 28,
        ENumCategories = 29,
    };

    // DWARF decl :2008; value TERAMATI from .rodata 0x75D7DC.
    // ScanForNearbyEntities compares against the inlined
    // literal 500, not this symbol (TERAMATI).
    static const uint32 ms_iScanFrequency; // 500

    TInterestingEvent m_Events[8];           // 0x00
    uint8 m_EventPriorities[29];             // 0x80
    uint8 m_pad9D;                           // 0x9D
    uint16 m_EventDurations[29];             // 0x9E
    uint32 m_NextTimeToAcceptEvents[29];     // 0xD8
    uint8 m_bIsActive : 1;                   // 0x14C bit0
    uint8 m_bIgnoreEventsBehindPlayer : 1;   // 0x14C bit1
    uint8 m_bWaitForEventDurationToComplete : 1; // 0x14C bit2
    uint8 m_bUseTimeDelayBeforeAddingSimilarEvent : 1; // bit3
    uint8 m_pad14D[3];                       // 0x14D
    uint32 m_iCurrentFrameCounter;           // 0x150
    uint32 m_iLastScanTime;                  // 0x154
    float m_fEventRadius;                    // 0x158
    // Unions suppress CVector's default member initialisers:
    // the original ctor leaves both vectors untouched
    // (quirk TERAMATI).
    union { CVector m_ScanOrigin; };         // 0x15C
    union { CVector m_ViewVec; };            // 0x168
    int8 m_iLookingAtEvent;                  // 0x174
    uint8 m_pad175[3];                       // 0x175

    CInterestingEvents();  // 0x5BE93C C1/C2
    ~CInterestingEvents(); // 0x5BEA5C D1/D2

    // 0x5BEB34. Repeat-sector ped/vehicle scan; feeds Add()
    // on g_InterestingEvents (quirk, see above).
    void ScanForNearbyEntities();
    // 0x5BEE88. Highest-priority unexpired event, with a
    // rand() tie-break that can also replace a higher
    // priority; sets m_iLookingAtEvent. While
    // m_bWaitForEventDurationToComplete, an unexpired
    // looked-at event is returned as-is.
    const TInterestingEvent* GetInterestingEvent();
    // 0x5BEF7C. No-op when `event` is not one of m_Events.
    void InvalidateEvent(const TInterestingEvent* event);
    // 0x5BF088. Drops events with no clear line of sight
    // from the active camera (buildings only).
    void InvalidateNonVisibleEvents();
    // 0x5B8EF4. Type index is unchecked (quirk TERAMATI).
    void Add(EType type, CEntity* entity);
};

VALIDATE_SIZE(CInterestingEvents, 0x178);
VALIDATE_OFFSET(CInterestingEvents, m_Events, 0x0);
VALIDATE_OFFSET(CInterestingEvents, m_EventPriorities, 0x80);
VALIDATE_OFFSET(CInterestingEvents, m_EventDurations, 0x9E);
VALIDATE_OFFSET(CInterestingEvents, m_NextTimeToAcceptEvents, 0xD8);
VALIDATE_OFFSET(CInterestingEvents, m_iCurrentFrameCounter, 0x150);
VALIDATE_OFFSET(CInterestingEvents, m_iLastScanTime, 0x154);
VALIDATE_OFFSET(CInterestingEvents, m_fEventRadius, 0x158);
VALIDATE_OFFSET(CInterestingEvents, m_ScanOrigin, 0x15C);
VALIDATE_OFFSET(CInterestingEvents, m_ViewVec, 0x168);
VALIDATE_OFFSET(CInterestingEvents, m_iLookingAtEvent, 0x174);

// 0xC8C180. Defined in InterestingEvents.cpp.
extern CInterestingEvents g_InterestingEvents;
