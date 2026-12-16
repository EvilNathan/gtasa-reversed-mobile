#include "PedPath.h"

#include <cmath>

#include "../Core/World.h"               // CWorld, CEntity, CPtrList
#include "../ModelInfo/BaseModelInfo.h"  // CBaseModelInfo, CColModel

// Reimplemented from arm64 disassembly of the locked target
// build: CalcPedRoute 0x3E2490, AddBlockadeSectorList 0x3E2E04,
// AddBlockade 0x3E2E6C, AddBuildingBlockade 0x3E3160,
// AddBuildingBlockadeSectorList 0x3E3468. Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Local/parameter names are the DWARF names.
//
// ModelInfo/ModelInfo.h cannot be included with Core/World.h
// (placeholder redefinitions), so CModelInfo::ms_modelInfoPtrs
// is reached by asm label; the entry layout is the canonical
// CBaseModelInfo (m_pColModel at +0x30, bound-sphere radius at
// colModel +0x24).
extern CBaseModelInfo* ModelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0

namespace {

// Inlined PossiblyAddThisNode / RemoveNodeFromList /
// AddNodeToList (pedpath.h:70/73/75, no symbols in this build).
// AddNodeToList inserts at the head of the bucket list;
// PossiblyAddThisNode only relinks when the new distance beats
// the stored one, and stamps DistanceToTarget after linking.
void RemoveNodeFromList(CPedPathNode* pNode) {
    pNode->pPrevious->pNext = pNode->pNext;
    if (pNode->pNext)
        pNode->pNext->pPrevious = pNode->pPrevious;
}

void AddNodeToList(CPedPathNode* pNode, CPedPathNode* pListHead) {
    pNode->pNext = pListHead->pNext;
    pNode->pPrevious = pListHead;
    if (pListHead->pNext)
        pListHead->pNext->pPrevious = pNode;
    pListHead->pNext = pNode;
}

void PossiblyAddThisNode(CPedPathNode* pNode, int16 Distance,
                         CPedPathNode* pListHead) {
    if (pNode->BlockedState != CPedPathNode::BLST_FREE)
        return;
    if (pNode->DistanceToTarget <= Distance)
        return;
    if (pNode->DistanceToTarget !=
        CPedPathNode::LARGESTPOSSIBLEDISTANCE)
        RemoveNodeFromList(pNode);
    AddNodeToList(pNode, pListHead);
    pNode->DistanceToTarget = Distance;
}

// Shared body of AddBlockade / AddBuildingBlockade: the two
// originals are instruction-identical apart from the building
// type check in the latter (TERAMATI), including marking cells
// BLST_CAR (1) rather than BLST_BUILDING (2).
void AddBlockadeCommon(CEntity* pEntity,
                       CPedPathNode (*aNodes)[40],
                       CVector* pTopLeftPoint) {
    // GetColModel is called once per field in the original.
    float LengthFront =
        pEntity->GetColModel().m_boxBound.m_vecMax.y;
    float LengthBack =
        pEntity->GetColModel().m_boxBound.m_vecMin.y;
    float HalfWidth =
        pEntity->GetColModel().m_boxBound.m_vecMax.x;
    // GetMatrix() (allocate-if-needed) is re-evaluated per field
    // in the original. Side = matrix column 0 (xx, yx),
    // Forward = column 1 (xy, yy).
    CVector Forward;
    Forward.x = pEntity->GetMatrix().xy;
    Forward.y = pEntity->GetMatrix().yy;
    CVector Side;
    Side.x = pEntity->GetMatrix().xx;
    Side.y = pEntity->GetMatrix().yx;
    float DeltaThingX =
        pTopLeftPoint->x - pEntity->GetMatrix().tx;
    float DeltaThingY =
        pTopLeftPoint->y - pEntity->GetMatrix().ty;

    // Bound-sphere vs 28x28 grid square early-outs. GetBoundCentre
    // and the radius lookup are repeated for every check in the
    // original (TERAMATI). Only max.x is used for the side extent
    // below; min.x is never read (quirk, TERAMATI).
    if (pEntity->GetBoundCentre().x +
            ModelInfoPtrs[pEntity->m_nModelIndex]
                ->m_pColModel->m_sphereBound.m_fRadius <
        pTopLeftPoint->x)
        return;
    if (pEntity->GetBoundCentre().y +
            ModelInfoPtrs[pEntity->m_nModelIndex]
                ->m_pColModel->m_sphereBound.m_fRadius <
        pTopLeftPoint->y)
        return;
    if (pEntity->GetBoundCentre().x -
            ModelInfoPtrs[pEntity->m_nModelIndex]
                ->m_pColModel->m_sphereBound.m_fRadius >
        pTopLeftPoint->x + 28.0f)
        return;
    if (pEntity->GetBoundCentre().y -
            ModelInfoPtrs[pEntity->m_nModelIndex]
                ->m_pColModel->m_sphereBound.m_fRadius >
        pTopLeftPoint->y + 28.0f)
        return;

    LengthFront += 0.3f;
    LengthBack += -0.3f;
    HalfWidth += 0.3f;

    for (int16 CountX = 0; CountX < 40; CountX++) {
        float DeltaX = CountX * 0.7f + DeltaThingX;
        for (int16 CountY = 0; CountY < 40; CountY++) {
            if (aNodes[CountX][CountY].BlockedState !=
                CPedPathNode::BLST_FREE)
                continue;
            float DeltaY = CountY * 0.7f + DeltaThingY;
            float DotProductSide =
                std::fabs(Side.y * DeltaY + Side.x * DeltaX);
            if (DotProductSide >= HalfWidth)
                continue;
            float DotProductFront =
                Forward.y * DeltaY + Forward.x * DeltaX;
            if (DotProductFront < LengthFront &&
                DotProductFront > LengthBack)
                aNodes[CountX][CountY].BlockedState =
                    CPedPathNode::BLST_CAR;
        }
    }
}

} // namespace

void CPedPath::AddBlockade(CEntity* pEntity,
                           CPedPathNode (*aNodes)[40],
                           CVector* pTopLeftPoint) {
    AddBlockadeCommon(pEntity, aNodes, pTopLeftPoint);
}

void CPedPath::AddBuildingBlockade(CEntity* pEntity,
                                   CPedPathNode (*aNodes)[40],
                                   CVector* pTopLeftPoint) {
    if (pEntity->m_info.nType != 1) // building
        return;
    AddBlockadeCommon(pEntity, aNodes, pTopLeftPoint);
}

void CPedPath::AddBlockadeSectorList(CPtrList& list,
                                     CPedPathNode (*aNodes)[40],
                                     CVector* pTopLeftPoint) {
    for (CPtrNode* pNode = list.GetHeadPtr(); pNode;
         pNode = pNode->m_pNext) {
        CEntity* pEntity =
            static_cast<CEntity*>(pNode->m_pVoid);
        if (pEntity->m_nScanCode != CWorld::ms_nCurrentScanCode &&
            pEntity->m_nFlags.bUsesCollision) {
            pEntity->m_nScanCode = CWorld::ms_nCurrentScanCode;
            AddBlockade(pEntity, aNodes, pTopLeftPoint);
        }
    }
}

void CPedPath::AddBuildingBlockadeSectorList(
    CPtrList& list, CPedPathNode (*aNodes)[40],
    CVector* pTopLeftPoint) {
    for (CPtrNode* pNode = list.GetHeadPtr(); pNode;
         pNode = pNode->m_pNext) {
        CEntity* pEntity =
            static_cast<CEntity*>(pNode->m_pVoid);
        if (pEntity->m_nScanCode != CWorld::ms_nCurrentScanCode &&
            pEntity->m_nFlags.bUsesCollision) {
            pEntity->m_nScanCode = CWorld::ms_nCurrentScanCode;
            AddBuildingBlockade(pEntity, aNodes, pTopLeftPoint);
        }
    }
}

uint8 CPedPath::CalcPedRoute(uint8 Flag, CVector StartCoors,
                             CVector TargetCoors,
                             CVector* pCoorsList,
                             int16* pNumNodesGiven,
                             int16 NumNodesRequested) {
    CPedPathNode aNodes[40][40];
    CPedPathNode aDistList[416];
    int16 CountX, CountY;

    *pNumNodesGiven = 0;
    if (std::fabs(TargetCoors.x - StartCoors.x) > 23.8f)
        return 0;
    if (std::fabs(TargetCoors.y - StartCoors.y) > 23.8f)
        return 0;
    if (std::fabs(TargetCoors.z - StartCoors.z) > 23.8f)
        return 0;

    CVector TopLeftPoint;
    TopLeftPoint.x =
        (StartCoors.x + TargetCoors.x) * 0.5f - 14.0f;
    TopLeftPoint.y =
        (StartCoors.y + TargetCoors.y) * 0.5f - 14.0f;
    TopLeftPoint.z = (StartCoors.z + TargetCoors.z) * 0.5f;

    int16 StartX = static_cast<int16>(
        (StartCoors.x - TopLeftPoint.x) / 0.7f);
    int16 TargetX = static_cast<int16>(
        (TargetCoors.x - TopLeftPoint.x) / 0.7f);
    int16 StartY = static_cast<int16>(
        (StartCoors.y - TopLeftPoint.y) / 0.7f);
    int16 TargetY = static_cast<int16>(
        (TargetCoors.y - TopLeftPoint.y) / 0.7f);
    if (StartX == TargetX && StartY == TargetY)
        return 0;

    for (CountX = 0; CountX < 40; CountX++) {
        for (CountY = 0; CountY < 40; CountY++) {
            aNodes[CountX][CountY].BlockedState =
                CPedPathNode::BLST_FREE;
            aNodes[CountX][CountY].X = static_cast<int8>(CountX);
            aNodes[CountX][CountY].Y = static_cast<int8>(CountY);
            aNodes[CountX][CountY].DistanceToTarget =
                CPedPathNode::LARGESTPOSSIBLEDISTANCE;
        }
    }

    CWorld::AdvanceCurrentScanCode();

    // Sector range covering the 28x28 grid. nRight/nTop are only
    // clamped above (119), nLeft/nBottom only below (0), so a
    // grid far outside the world still loops with (x & 15) /
    // (y & 15) repeat-sector wraparound (TERAMATI).
    int32 nRight = static_cast<int32>(
                       std::floor((TopLeftPoint.x + 28.0f) / 50.0f)) +
                   60;
    if (nRight > 119)
        nRight = 119;
    int32 nTop = static_cast<int32>(
                     std::floor((TopLeftPoint.y + 28.0f) / 50.0f)) +
                 60;
    if (nTop > 119)
        nTop = 119;

    if (Flag != PPFLG_CANJUMPCARS) {
        int32 nBottom = static_cast<int32>(
                            std::floor(TopLeftPoint.y / 50.0f)) +
                        60;
        if (nBottom < 0)
            nBottom = 0;
        int32 nLeft = static_cast<int32>(
                          std::floor(TopLeftPoint.x / 50.0f)) +
                      60;
        if (nLeft < 0)
            nLeft = 0;
        for (int32 LoopY = nBottom; LoopY <= nTop; LoopY++) {
            for (int32 LoopX = nLeft; LoopX <= nRight; LoopX++) {
                CRepeatSector& rsector =
                    CWorld::ms_aRepeatSectors[((LoopY & 15) << 4) |
                                              (LoopX & 15)];
                // Vehicles [0] and objects [2]; buildings are
                // never scanned here (TERAMATI).
                AddBlockadeSectorList(rsector.m_ptrListArray[0],
                                      aNodes, &TopLeftPoint);
                AddBlockadeSectorList(rsector.m_ptrListArray[2],
                                      aNodes, &TopLeftPoint);
            }
        }
    }

    for (int32 i = 0; i < 416; i++) {
        aDistList[i].pNext = nullptr;
        aDistList[i].pPrevious = nullptr;
    }

    CPedPathNode* pStartNode = &aNodes[StartX][StartY];
    CPedPathNode* pTargetNode = &aNodes[TargetX][TargetY];
    // The target cell is force-unblocked even if a blockade
    // covered it (TERAMATI).
    pTargetNode->BlockedState = CPedPathNode::BLST_FREE;
    pTargetNode->DistanceToTarget = 0;
    pTargetNode->pNext = nullptr;
    pTargetNode->pPrevious = &aDistList[0];
    aDistList[0].pNext = pTargetNode;

    // Dijkstra from the target, bucketed by distance: straight
    // steps cost 5, diagonals 7. Neighbour order per node is
    // [X-1][*], [X+1][*], [X][Y-1], [X][Y+1] (TERAMATI). The
    // bucket array has 416 entries while CurrentDist runs to
    // 413, so a node expanded at distance >= 409 could index
    // aDistList[414..420] — past the array into TopLeftPoint /
    // aNodes in the original stack layout. Whether that is
    // reachable in play is BELUM TERBUKTI; the layout here
    // keeps the same unchecked indexing.
    CPedPathNode* pCurrentNode = nullptr;
    bool found = false;
    for (int16 CurrentDist = 0; CurrentDist != 414;
         CurrentDist++) {
        pCurrentNode = aDistList[CurrentDist].pNext;
        while (pCurrentNode) {
            if (pCurrentNode == pStartNode) {
                found = true;
                break;
            }
            int16 straight = static_cast<int16>(CurrentDist + 5);
            int16 diagonal = static_cast<int16>(CurrentDist + 7);
            CPedPathNode* pStraightList = &aDistList[straight];
            CPedPathNode* pDiagonalList = &aDistList[diagonal];
            int8 X = pCurrentNode->X;
            int8 Y = pCurrentNode->Y;
            if (X >= 1) {
                ::PossiblyAddThisNode(&aNodes[X - 1][Y], straight,
                                    pStraightList);
                if (Y >= 1)
                    ::PossiblyAddThisNode(&aNodes[X - 1][Y - 1],
                                        diagonal, pDiagonalList);
                if (Y <= 38)
                    ::PossiblyAddThisNode(&aNodes[X - 1][Y + 1],
                                        diagonal, pDiagonalList);
            }
            if (X <= 38) {
                ::PossiblyAddThisNode(&aNodes[X + 1][Y], straight,
                                    pStraightList);
                if (Y >= 1)
                    ::PossiblyAddThisNode(&aNodes[X + 1][Y - 1],
                                        diagonal, pDiagonalList);
                if (Y <= 38)
                    ::PossiblyAddThisNode(&aNodes[X + 1][Y + 1],
                                        diagonal, pDiagonalList);
            }
            if (Y >= 1)
                ::PossiblyAddThisNode(&aNodes[X][Y - 1], straight,
                                    pStraightList);
            if (Y <= 38)
                ::PossiblyAddThisNode(&aNodes[X][Y + 1], straight,
                                    pStraightList);
            pCurrentNode = pCurrentNode->pNext;
        }
        if (found)
            break;
    }
    if (!found)
        return 0;

    *pNumNodesGiven = 0;
    if (NumNodesRequested < 1)
        return 1;
    pCurrentNode = pStartNode;
    if (pCurrentNode == pTargetNode)
        return 1;

    // Walk back to the target, always taking the first
    // neighbour (in the order below) whose distance + step cost
    // equals the current distance. If none matches, pNextNode
    // stays nullptr and is dereferenced, as in the original.
    // C is never incremented (quirk, TERAMATI): pCoorsList[0] is
    // reset to TopLeftPoint every step, while the X/Y offsets
    // accumulate onto pCoorsList[*pNumNodesGiven].
    int16 C = 0;
    for (;;) {
        int8 X = pCurrentNode->X;
        int8 Y = pCurrentNode->Y;
        int16 Distance = pCurrentNode->DistanceToTarget;
        CPedPathNode* pNextNode = nullptr;
        if (X > 0 &&
            aNodes[X - 1][Y].DistanceToTarget + 5 == Distance)
            pNextNode = &aNodes[X - 1][Y];
        else if (X <= 38 &&
                 aNodes[X + 1][Y].DistanceToTarget + 5 == Distance)
            pNextNode = &aNodes[X + 1][Y];
        else if (Y > 0 &&
                 aNodes[X][Y - 1].DistanceToTarget + 5 == Distance)
            pNextNode = &aNodes[X][Y - 1];
        else if (Y <= 38 &&
                 aNodes[X][Y + 1].DistanceToTarget + 5 == Distance)
            pNextNode = &aNodes[X][Y + 1];
        else if (X >= 1 && Y > 0 &&
                 aNodes[X - 1][Y - 1].DistanceToTarget + 7 ==
                     Distance)
            pNextNode = &aNodes[X - 1][Y - 1];
        else if (X >= 1 && Y <= 38 &&
                 aNodes[X - 1][Y + 1].DistanceToTarget + 7 ==
                     Distance)
            pNextNode = &aNodes[X - 1][Y + 1];
        else if (X <= 38 && Y >= 1 &&
                 aNodes[X + 1][Y - 1].DistanceToTarget + 7 ==
                     Distance)
            pNextNode = &aNodes[X + 1][Y - 1];
        else if (X <= 38 && Y <= 38 &&
                 aNodes[X + 1][Y + 1].DistanceToTarget + 7 ==
                     Distance)
            pNextNode = &aNodes[X + 1][Y + 1];
        pCurrentNode = pNextNode;

        pCoorsList[C] = TopLeftPoint;
        pCoorsList[*pNumNodesGiven].x +=
            pCurrentNode->X * 0.7f;
        pCoorsList[*pNumNodesGiven].y +=
            pCurrentNode->Y * 0.7f;
        (*pNumNodesGiven)++;
        if (*pNumNodesGiven >= NumNodesRequested)
            return 1;
        if (pCurrentNode == pTargetNode)
            return 1;
    }
}
