#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CPedList + CPointList + CFormation — originals in
// Task/TaskAllocator/formation.h (DWARF decl lines 23 / 49 /
// 151) and formation.cpp. All 10 ledger CFormation symbols
// reimplemented in Formation.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, 0x667A00..0x668C08). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// The CPedList/CPointList method bodies are separate ledger
// classes (still unmapped) and are only declared here; every
// use inside formation.cpp inlines Empty()/AddPoint(), so
// Formation.cpp reproduces those inlined bodies locally
// (TERAMATI) instead of calling the out-of-line symbols.
// Neither list class nor CFormation has a ctor/dtor symbol
// in the binary (TERAMATI, nm), so the implicit ones stand;
// the zero member initialisers below only make the local
// lists deterministic where the original read stack garbage
// past the 24th point (see Formation.cpp).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/Cover.cpp carries a local PointListLayout copy of
//   CPointList and an asm-label declaration of
//   FindCoverPointsBehindBox; tests/collision_stubs.cpp and
//   Peds/PedGroup.cpp carry weak/asm references to five of
//   the CFormation symbols defined here (the strong
//   definitions here win over the weak stubs).

class CPed;
class CVehicle;
class CMatrix;
class CPedGroupMembership;

// CPedList (formation.h:23, size 0xF8, DWARF).
class CPedList {
public:
    int32 m_nMembers = 0;        // 0x00
    // 0x04 padding
    CPed* m_aMembers[30] = {};   // 0x08

    // Declared only; separate ledger class (0x6672DC..).
    void Empty();
    void BuildListFromGroup_NoLeader(
        CPedGroupMembership* membership);
    void BuildListFromGroup_NotInCar_NoLeader(
        CPedGroupMembership* membership);
    void BuildListOfPedsOfPedType(int32 pedType);
    void RemovePedsThatDontListenToPlayer();
    void RemovePedsAttackingPedType(int32 pedType);
    void ExtractPedsWithGuns(CPedList& out);
    void AddMember(CPed* ped);
    void FillUpHoles();
};
VALIDATE_SIZE(CPedList, 0xF8);
VALIDATE_OFFSET(CPedList, m_nMembers, 0x0);
VALIDATE_OFFSET(CPedList, m_aMembers, 0x8);

// CPointList (formation.h:49, size 0x13C, DWARF).
class CPointList {
public:
    // formation.h:52 (DWARF); value INFERENSI from the
    // 24-element arrays and the AddPoint cap at 23.
    static constexpr int32 MAX_NUM_POINTS = 24;

    int32 m_nPoints = 0;                  // 0x000
    CVector m_aPoints[24] = {};           // 0x004
    bool m_aPointHasBeenClaimed[24] = {}; // 0x124

    // Declared only; separate ledger class (0x667910..).
    void Empty();
    void AddPoint(CVector point);
    void MergeListsRemovingDoubles(CPointList* listA,
                                   CPointList* listB);
};
VALIDATE_SIZE(CPointList, 0x13C);
VALIDATE_OFFSET(CPointList, m_nPoints, 0x0);
VALIDATE_OFFSET(CPointList, m_aPoints, 0x4);
VALIDATE_OFFSET(CPointList, m_aPointHasBeenClaimed, 0x124);

// CFormation (formation.h:151, DWARF byte_size 1: all-static).
class CFormation {
public:
    static CPointList m_Destinations;       // 0xC9F618
    static CPedList m_DestinationPeds;      // 0xC9F758
    static CPedList m_Peds;                 // 0xC9F850
    static int32 m_aPedLinkToDestinations[8];      // 0xC9F948
    static int32 m_aFinalPedLinkToDestinations[8]; // 0xC9F968

    // Ring of gather points around the leader ped; radius
    // from a table for 1..4 members, else 2.5 (TERAMATI).
    static void GenerateGatherDestinations(CPedList* pedList,
                                           CPed* leader); // 0x667A00
    // Two columns of gather points beside the vehicle.
    static void GenerateGatherDestinations_AroundCar(
        CPedList* pedList, CVehicle* vehicle); // 0x667B64
    // Index of the nearest unclaimed destination, or -1;
    // *dist += best distance (1e7 when none), not assigned
    // (quirk TERAMATI).
    static int32 FindNearestAvailableDestination(
        CVector pos, float& dist); // 0x667D90
    // Scale ped positions onto the destination cloud and
    // greedily assign nearest destinations (repeated
    // identically m_Peds.m_nMembers times, quirk TERAMATI).
    static void DistributeDestinations(CPedList* pedList); // 0x667E2C
    // Assign each destination to the unassigned ped with
    // the best cover score (> 0.4) against the threat.
    static void DistributeDestinations_CoverPoints(
        CPedList* pedList, CVector threatPos); // 0x6682A4
    // Assign each ped to its nearest target ped, at most
    // max(ceil(peds/targets), 2) peds per target.
    static void DistributeDestinations_PedsToAttack(
        CPedList* pedList); // 0x6683F4
    // Writes the assigned target ped to *out, only when the
    // ped is found with a non-negative final link.
    static void ReturnTargetPedForPed(CPed* ped,
                                      CPed** out); // 0x6685D0
    // Fixed 24-entry scan of m_Peds (count ignored, quirk
    // TERAMATI); true + destination written on a match with
    // a non-negative final link.
    static bool ReturnDestinationForPed(CPed* ped,
                                        CVector& out); // 0x668630
    // Cover destinations behind slow cars and usable
    // objects within radius of the threat position.
    static void FindCoverPoints(CVector threatPos,
                                float radius); // 0x668698
    // Up to two points behind the box corners adjacent to
    // the corner nearest the threat. The sphereCentre
    // argument is never read (TERAMATI: x2 untouched).
    static void FindCoverPointsBehindBox(
        CPointList* list, CVector threatPos, CMatrix* matrix,
        const CVector* sphereCentre, const CVector* boxMin,
        const CVector* boxMax, float radius); // 0x668978
};
VALIDATE_SIZE(CFormation, 0x1);
