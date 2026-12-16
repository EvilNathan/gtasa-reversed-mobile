#pragma once

#include "../../core/Types.h"
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CPedAcquaintanceScanner -- original decl Peds/PedIntelligence.h:571
// (DWARF, size 0x10), bodies in Peds/PedIntelligence.cpp. All 7
// ledger rows are reimplemented in PedAcquaintanceScanner.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The scanner is timer-gated: ScanForPedAcquaintanceEvents only
// scans once m_timer expires, then FindClosestAcquaintance picks
// alive acquaintances in front of the ped (dot product against
// ms_fThresholdDotProduct, waived when either ped is in a
// vehicle), filters them through the decision maker's responses
// to event types 36/37/39/40, and ScanAcquaintanceTypes turns a
// hate (slot 4) match into an acquaintance event.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskTimer comes from Task/TaskComplexFollowNodeRoute.h (as
//   in AttractorScanner.h); TaskSimpleCarDrive.h/TaskSimpleInAir.h/
//   TaskSimpleSay.h carry duplicates and Events/EventHandler.h
//   carries a 0x10-sized variant -- do not include those in the
//   same TU.
// - CPed/CEntity are forward-declared only; Ped.h cannot be
//   included (stand-in CPedIntelligence/CAcquaintance), so the
//   .cpp reaches ped/intelligence fields by raw offset (each
//   offset noted there) and other classes through asm-labelled
//   externals with the original mangled names.
// - Task/TaskComplexKillAllThreats.cpp carries a local
//   AcquaintanceScanner layout copy plus an asm external for
//   FindClosestAcquaintance; replace both with this header.
// - PedIntelligence.cpp, Events/EventDamage.cpp and
//   Task/TaskComplexKillPedOnFootStealth.cpp reach the statics
//   below through asm labels; the definitions live here now.
// - The DWARF inline-only ctor (const bool x3, decl line 580),
//   dtor (586), SetActivationState (588) and GetTimer (610)
//   emitted no ledger symbol and are not declared here; their
//   exact bodies are BELUM TERBUKTI from this batch (the
//   stack-construction field writes in TaskComplexKillAllThreats
//   suggest ctor arg order = member order, INFERENSI).
// - DWARF marks the data members and ScanAcquaintanceTypes/
//   AddAcquaintanceEvent/IsScanPermitted protected; everything
//   is public here for the host tests. Access does not affect
//   ABI/mangling.

class CPed;
class CEntity;

class CPedAcquaintanceScanner {
public:
    // Statics (DWARF decl lines 575-578, non-const; values
    // TERAMATI from .data/.bss of the locked build).
    static int32 ms_iAcquaintanceScanPeriod;            // 0x88C258, 500
    static int32 ms_iAcquaintanceLatencyPeriodDefinite; // 0x88C25C, 3000
    static int32 ms_iAcquaintanceLatencyPeriodMaybe;    // 0x88C260, 200
    // 0xC8C178, in .bss (0.0f at load); who raises it at runtime
    // is BELUM TERBUKTI from this batch.
    static float ms_fThresholdDotProduct;

    CTaskTimer m_timer;                    // 0x00
    bool m_bActivatedEverywhere;           // 0x0C
    bool m_bActivatedInVehicle;            // 0x0D
    bool m_bActivatedDuringScriptCommands; // 0x0E
    uint8 m_pad0F;                         // 0x0F

    // 0x5B7DE0. Timer gate first (an inactive or stopped timer
    // is (re)started and the scan is skipped that call, quirk
    // TERAMATI); on expiry the timer restarts with
    // ms_iAcquaintanceScanPeriod and, if IsScanPermitted, the
    // closest acquaintance of any type (-1) is sought. The
    // found ped/index are discarded.
    void ScanForPedAcquaintanceEvents(CPed& ped, CEntity** entities,
                                      int32 maxEntities);

    // 0x5B7FD8. *outPed is cleared first; maxEntities < 1
    // returns at once (*outIndex untouched, quirk TERAMATI).
    // Candidates (at most 16 stack slots, unchecked -- a larger
    // maxEntities overflows the original frame, quirk TERAMATI)
    // are then re-scanned in order through
    // ScanAcquaintanceTypes until one reports slot 4.
    void FindClosestAcquaintance(CPed& ped, int32 acquaintanceType,
                                 CEntity** entities,
                                 int32 maxEntities, CPed*& outPed,
                                 int32& outIndex);

    // 0x5B8C30. Starts m_timer now with the given duration;
    // m_bIsStopped is left untouched (quirk TERAMATI).
    void SetTimer(int32 duration);

    // 0x5B8630. Scans acquaintance slots 4 down towards
    // currentType; only a slot-4 match with a non-zero
    // CanSeeEntityWithLights result is recorded in
    // outPed/outIndex (lower slots fall through, quirk
    // TERAMATI). With acquaintanceType -1 the match also queues
    // an event via AddAcquaintanceEvent and restarts m_timer
    // with the definite/maybe latency. Returns the slot, the
    // requested type, or -1.
    int32 ScanAcquaintanceTypes(const CPed& ped,
                                int32 acquaintanceType,
                                int32 currentType, CPed* otherPed,
                                CPed*& outPed, int32& outIndex);

    // 0x5B88F8. Queues the acquaintance event for slot 0..4
    // (Respect/Like/SeenCop/Dislike/Hate, names INFERENSI from
    // the vtable symbols TERAMATI) on the ped's event group, or
    // on its group intelligence for a hate match during a riot
    // / with cheat 0x16 active. `this` is never read (TERAMATI;
    // the ScanAcquaintanceTypes call site does not even set it).
    bool AddAcquaintanceEvent(const CPed& ped,
                              int32 acquaintanceType, CPed* otherPed);

    // 0x5B7EE0.
    bool IsScanPermitted(const CPed& ped) const;

    // 0x5B840C. Static (no this in DWARF/disassembly).
    static bool CanJoinLARiot(const CPed& ped, const CPed& otherPed);
};

VALIDATE_SIZE(CPedAcquaintanceScanner, 0x10);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_timer, 0x0);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_bActivatedEverywhere, 0xC);
VALIDATE_OFFSET(CPedAcquaintanceScanner, m_bActivatedInVehicle, 0xD);
VALIDATE_OFFSET(CPedAcquaintanceScanner,
                m_bActivatedDuringScriptCommands, 0xE);
