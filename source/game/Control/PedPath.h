#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

class CEntity;
class CPtrList;

// CPedPathNode + CPedPath — original in Control/pedpath.cpp/.h
// (DWARF decl pedpath.h:36 / :55). All 5 ledger CPedPath symbols
// reimplemented in PedPath.cpp from the arm64 disassembly at
// 0x3E2490..0x3E34D0 of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF /
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// CPedPath is static-only (DWARF byte_size 1). PossiblyAddThisNode
// / RemoveNodeFromList / AddNodeToList are declared in DWARF
// (pedpath.h:70/73/75) but have no symbol in this build — they
// are inlined into CalcPedRoute, so they are declared here
// without a definition (file-local equivalents in PedPath.cpp).
//
// Quirks kept (TERAMATI), details in PedPath.cpp:
// - AddBuildingBlockade marks nodes BLST_CAR (1), never
//   BLST_BUILDING (2), exactly like AddBlockade.
// - CalcPedRoute's output loop never increments its C index, so
//   pCoorsList[0] is overwritten with TopLeftPoint on every step
//   and points[1..] only get X*0.7 / Y*0.7 added onto whatever
//   the caller left in them (z is never written past [0]).
// - CalcPedRoute only scans the vehicle/object repeat-sector
//   lists for blockades; buildings are never added there, and
//   any Flag != PPFLG_CANJUMPCARS (including PPFLG_FREETHENJUMP)
//   takes the blockade path in this single pass.

// pedpath.h:36, size 0x18. One cell of the 40x40 ped-route grid;
// X/Y are the cell indices, DistanceToTarget is the Dijkstra
// cost from the target cell (LARGESTPOSSIBLEDISTANCE = unreached).
class CPedPathNode {
public:
    enum {
        BLST_FREE = 0,
        BLST_CAR = 1,
        BLST_BUILDING = 2,
    };
    enum { LARGESTPOSSIBLEDISTANCE = 32767 };

    uint8 BlockedState;        // 0x00
    int8 X;                    // 0x01
    int8 Y;                    // 0x02
    uint8 m_pad03;             // 0x03, never written (TERAMATI)
    int16 DistanceToTarget;    // 0x04
    uint8 m_pad06[2];          // 0x06, never written (TERAMATI)
    CPedPathNode* pNext;       // 0x08
    CPedPathNode* pPrevious;   // 0x10
};

VALIDATE_SIZE(CPedPathNode, 0x18);
VALIDATE_OFFSET(CPedPathNode, BlockedState, 0x00);
VALIDATE_OFFSET(CPedPathNode, X, 0x01);
VALIDATE_OFFSET(CPedPathNode, Y, 0x02);
VALIDATE_OFFSET(CPedPathNode, DistanceToTarget, 0x04);
VALIDATE_OFFSET(CPedPathNode, pNext, 0x08);
VALIDATE_OFFSET(CPedPathNode, pPrevious, 0x10);

class CPedPath {
public:
    enum {
        PPFLG_FREEPATHONLY = 0,
        PPFLG_CANJUMPCARS = 1,
        PPFLG_FREETHENJUMP = 2,
    };

    // 0x3E2490. Dijkstra over a 40x40 grid of 0.7-unit cells
    // centred between Start/Target (TopLeftPoint = midpoint -
    // 14 in x/y, midpoint z). Returns 1 when a route was found
    // (even if NumNodesRequested < 1, giving 0 points), 0 when
    // the points are > 23.8 apart on any axis, share a cell, or
    // no route exists within CurrentDist < 414. *pNumNodesGiven
    // is zeroed up front and again when the route is found.
    static uint8 CalcPedRoute(uint8 Flag, CVector StartCoors,
                              CVector TargetCoors,
                              CVector* pCoorsList,
                              int16* pNumNodesGiven,
                              int16 NumNodesRequested);

    // Declared in DWARF, inlined in this build (no symbol);
    // semantics TERAMATI from the CalcPedRoute expansions.
    static void PossiblyAddThisNode(CPedPathNode* pNode,
                                    int16 Distance,
                                    CPedPathNode* pListHead);
    static void RemoveNodeFromList(CPedPathNode* pNode);
    static void AddNodeToList(CPedPathNode* pNode, int16 Distance,
                              CPedPathNode* pListHead);

    // 0x3E2E6C. Marks free grid cells inside the entity's
    // collision box (expanded 0.3) as BLST_CAR. Cells already
    // blocked keep their state. Early-out when the bound sphere
    // misses the 28x28 grid square.
    static void AddBlockade(CEntity* pEntity,
                            CPedPathNode (*aNodes)[40],
                            CVector* pTopLeftPoint);
    // 0x3E2E04. AddBlockade for every not-yet-scanned entity in
    // the list with bUsesCollision set; stamps the scan code
    // before the call.
    static void AddBlockadeSectorList(CPtrList& list,
                                      CPedPathNode (*aNodes)[40],
                                      CVector* pTopLeftPoint);
    // 0x3E3160. As AddBlockade, but only for entities whose
    // m_info.nType == 1 (building); still marks BLST_CAR.
    static void AddBuildingBlockade(CEntity* pEntity,
                                    CPedPathNode (*aNodes)[40],
                                    CVector* pTopLeftPoint);
    // 0x3E3468. Sector-list form of AddBuildingBlockade.
    static void AddBuildingBlockadeSectorList(
        CPtrList& list, CPedPathNode (*aNodes)[40],
        CVector* pTopLeftPoint);
};

VALIDATE_SIZE(CPedPath, 0x1);
