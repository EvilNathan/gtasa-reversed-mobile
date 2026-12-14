#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CCover + CCoverPoint layout — original in Task/cover.cpp
// (DWARF decl Task/cover.h:32 CCoverPoint, :56 CCover). All 16
// ledger CCover symbols reimplemented in Cover.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, 0x5D55CC..0x5D6B48). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// CCover is all-static (DWARF byte_size 1). Point types TERAMATI
// from use: 0 free, 1 object, 2 vehicle, 3 building 2d-effect.
// The three CCoverPoint methods are a separate ledger class and
// are only declared here (their bodies are inlined at the call
// sites in cover.cpp, TERAMATI); CleanUpForShutdown and
// CountVerticesShared are declared in the original header
// (cover.h:69/:77) but have no symbol in the binary, so they are
// omitted here (BELUM TERBUKTI whether they were inlined).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CPtrListDoubleLink below is the minimal DWARF layout
//   (PtrList.h:104, size 0x08); Core/World.h carries the full
//   CPtrList family. Including World.h here would pull in
//   ColModel.h/Entity.h, so the minimal copy lives here.
// - CEntity/CBuilding/CPed/CColTriangle are forward-declared;
//   Cover.cpp reaches their fields by raw offset (each offset
//   noted there) and external methods via asm labels with the
//   original mangled names.

class CEntity;
class CBuilding;
class CPed;
class CColTriangle;

// CPtrListDoubleLink (PtrList.h:104, size 0x08, DWARF). Node
// layout TERAMATI from the inlined AddItem/RemoveItem in
// CCover::Update: item +0x00, next +0x08, prev +0x10.
class CPtrListDoubleLink {
public:
    void* m_pHead = nullptr; // 0x00, CPtrNodeDoubleLink*

    void Flush(); // 0x4F29FC, external
};
VALIDATE_SIZE(CPtrListDoubleLink, 0x8);
VALIDATE_OFFSET(CPtrListDoubleLink, m_pHead, 0x0);

// CCoverPoint (cover.h:32, size 0x28, DWARF).
class CCoverPoint {
public:
    int8 m_Type;                       // 0x00
    int8 m_Usage;                      // 0x01
    uint8 m_CoverDirection;            // 0x02
    // 0x03 padding
    CVector m_Coors;                   // 0x04
    CEntity* m_pEntity;                // 0x10
    CPed* m_pPedsUsingThisCover[2];    // 0x18

    // Declared only; separate ledger class (0x5D676C/0x5D6800/
    // 0x5D6B48). Quirk TERAMATI in the inlined copy inside
    // FindAndReserveCoverPoint: for type 2 it reports room when
    // slot 0 is free OR slot 1 is occupied, so a full vehicle
    // point can be returned without being reserved.
    bool CanAccomodateAnotherPed();
    void ReserveCoverPointForPed(CPed* ped);
    void ReleaseCoverPointForPed(CPed* ped);
};
VALIDATE_SIZE(CCoverPoint, 0x28);
VALIDATE_OFFSET(CCoverPoint, m_Type, 0x0);
VALIDATE_OFFSET(CCoverPoint, m_Usage, 0x1);
VALIDATE_OFFSET(CCoverPoint, m_CoverDirection, 0x2);
VALIDATE_OFFSET(CCoverPoint, m_Coors, 0x4);
VALIDATE_OFFSET(CCoverPoint, m_pEntity, 0x10);
VALIDATE_OFFSET(CCoverPoint, m_pPedsUsingThisCover, 0x18);

class CCover {
public:
    static CCoverPoint m_aPoints[100]; // 0xC9B390
    static int32 m_NumPoints;          // 0xC9C330
    static CPtrListDoubleLink m_ListOfProcessedBuildings; // 0xC9C338
    static bool bRenderCoverPoints;    // 0xC9C340
    static int32 LastTimeRecorded;     // 0xC9C344
    static int32 SlowestTimeRecorded;  // 0xC9C348

    // m_NumPoints = 0, flush processed list, zero every m_Type
    // (other point fields are left stale, TERAMATI).
    static void Init();   // 0x5D55CC
    // Prune dead points, then by frame counter: &0x1F == 26
    // vehicle pool, == 28 object pool, else &7 == 5 building
    // sectors around the player.
    static void Update(); // 0x5D5610

    // Rejects duplicates: same entity for types 1/2, exact
    // coors for type 3, any point closer than 0.8, and points
    // 0.8..2.0 away whose direction differs by <32 or >223
    // (of 256) from dir (TERAMATI, sign as written).
    static void AddCoverPoint(int32 type, CEntity* entity,
                              CVector* coors, int8 usage,
                              uint8 dir); // 0x5D5C44
    static void RemoveCoverPointsForThisEntity(
        CEntity* entity); // 0x5D5E7C
    // Adds a type-3 point per cover 2d-effect (type 9) on the
    // building's model.
    static void FindCoverPointsForThisBuilding(
        CBuilding* building); // 0x5D5F04

    // Triangle helpers; indices are CColTriangle's three int32
    // vertex indices, vertices/normals are CVector arrays.
    static CVector FindVectorFromFirstToMissingVertex(
        CColTriangle* triangle, int32* pair,
        CVector* vertices); // 0x5D607C
    static float CalculateHorizontalSize(
        CColTriangle* triangle, CVector* vertices); // 0x5D60E0
    // Writes the two vertex indices that are not the lowest
    // (order follows the original branch tree, ties included).
    static void Find2HighestPoints(CColTriangle* triangle,
                                   CVector* vertices,
                                   int32& out1,
                                   int32& out2); // 0x5D613C
    // True when segment start..end crosses any triangle plane
    // inside the triangle (sign tests against the normals).
    static bool DoLineCheckWithinObject(
        CColTriangle* triangles, int32 count, CVector* vertices,
        CVector* normals, CVector start, CVector end); // 0x5D61C4

    static bool ShouldThisBuildingHaveItsCoverPointsCreated(
        CBuilding* building); // 0x5D5DF4
    // Nearest usable point within 15 (2D) and |dz| < 4 of the
    // ped; reserves it (see CCoverPoint quirk above). When
    // checkThreat is set, the point must also be closer to the
    // threat than the ped is, plus 4.
    static CCoverPoint* FindAndReserveCoverPoint(
        CPed* ped, CVector& threatPos,
        bool checkThreat); // 0x5D6474
    // Coordinates the ped should move to for this point; false
    // when the ped does not hold the point or it is unusable.
    static bool FindCoordinatesCoverPoint(
        CCoverPoint* point, CPed* ped, CVector& threatPos,
        CVector& out); // 0x5D6840

    // Direction byte <-> vector. Angle = atan2(-x, y) wrapped
    // to (0, 2pi], scaled by 255/(2pi) and truncated, so a
    // zero/positive-x direction yields 255, not 0 (TERAMATI).
    static uint8 FindDirFromVector(CVector vec); // 0x5D603C
    static CVector FindVectorFromDir(uint8 dir); // 0x5D67B4

    // Types 1..3 with a lost entity are freed (m_Type = 0,
    // m_NumPoints--); anything else is left alone.
    static void RemoveCoverPointIfEntityLost(
        CCoverPoint* point); // 0x5D6734
    // As above, plus type 3 only covers while the threat is on
    // the covered side of the point.
    static bool DoesCoverPointStillProvideCover(
        CCoverPoint* point, CVector threatPos); // 0x5D6A5C
};
VALIDATE_SIZE(CCover, 0x1);
