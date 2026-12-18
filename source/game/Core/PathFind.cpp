#include "PathFind.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// CPathFind reimplementation from arm64 disassembly of locked
// libGTASA.so (SHA-256 12527bfd...c6af11), 0x3DB3D4..0x3E2490 and
// Save/Load 0x57F1F8/0x57F2A0. Status: reversed, NOT verified.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Original quirks
// are preserved and noted inline; deliberate deviations (only where
// the original reads uninitialised memory / UB) are noted too.

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

EXT(void*, ext_Malloc, "_ZN10CMemoryMgr6MallocEm", (std::size_t)); // 0x6F7A68
EXT(void, ext_Free, "_ZN10CMemoryMgr4FreeEPv", (void*));            // 0x6F7A64
EXT(void, ext_TimerSuspend, "_ZN6CTimer7SuspendEv", ());            // 0x5047A4
EXT(void, ext_TimerResume, "_ZN6CTimer6ResumeEv", ());              // 0x5047F4
EXTV(uint32, ext_TimerMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint32, ext_TimerPrevMs, "_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
EXT(void, ext_RequestModel, "_ZN10CStreaming12RequestModelEii", (int32, int32)); // 0x3949E0
EXT(void, ext_RemoveModel, "_ZN10CStreaming11RemoveModelEi", (int32));           // 0x391FF0
EXT(RwStream*, ext_RwStreamOpen, "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv",
    (int32, int32, const void*));
EXT(void, ext_RwStreamClose, "_Z13RwStreamCloseP8RwStreamPv", (RwStream*, void*));
EXT(uint32, ext_RwStreamRead, "_Z12RwStreamReadP8RwStreamPvj",
    (RwStream*, void*, uint32));
EXT(void, ext_RwStreamReadInt32, "_Z17RwStreamReadInt32P8RwStreamPij",
    (RwStream*, int32*, uint32));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));       // 0x4EFAE0
EXT(CVector, ext_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32)); // 0x4EFEA8
EXT(float, ext_DistToLineSqr, "_ZN10CCollision13DistToLineSqrEPK7CVectorS2_S2_",
    (const CVector*, const CVector*, const CVector*));
EXT(bool, ext_IsSphereVisible, "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
    (void*, const CVector&, float));
EXT(void, ext_RwV3dTransformPoints,
    "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
    (void*, const void*, int32, const void*));
EXT(float, ext_FindGroundZ, "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
    (float, float, float, bool*, void**)); // 0x50F408, already reversed
EXT(void, ext_SaveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32)); // 0x575490
EXT(void, ext_LoadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32)); // 0x575588
EXTV(float, ext_NearClipZ, "_ZN5CDraw13ms_fNearClipZE");
EXTV(float, ext_FarClipZ, "_ZN5CDraw12ms_fFarClipZE");
EXTV(uint8, ext_TheCamera[], "TheCamera");                  // 0xBBA8D0
EXTV(void*, ext_VehiclePool, "_ZN6CPools15ms_pVehiclePoolE");
EXTV(char, ext_gString[], "gString");                       // 0xBC0CE8

CPathFind ThePaths;            // 0x9869C0
CNodeAddress EmptyNodeAddress; // 0x98B688 (BSS in original; Init does
                               // not set it — BELUM TERBUKTI who does)

// pathfind.cpp file statics (addresses TERAMATI).
static int32 NumTempExternalNodes;                 // 0x98B694
static CNodeAddress aNodesToBeCleared[5000];       // 0x98B698
static int16 DummyResult2;                         // 0x9904BA
static uint8 ToBeStreamed[64];                     // 0x99053C, [rx*8+ry]
static uint8 ToBeStreamedForScript[64];            // 0x99057C
static CVector gPathPosn;                          // 0x9905BC
static bool bPathsNeeded;                          // 0x9905C8 (name INFERENSI)
static bool bInteriorBeingBuilt;                   // 0x9905C9
static uint32 InteriorIDBeingBuilt;                // 0x9905CC
static int32 NewInteriorSlot;                      // 0x9905D0
static int32 NumNodesGiven;                        // 0x9905D4
static float XCoorGiven[64];                       // 0x9905D8
static float YCoorGiven[64];                       // 0x9906D8
static float ZCoorGiven[64];                       // 0x9907D8
static uint8 DontWanderGiven[64];                  // 0x9908D8
static int8 ConnectsToGiven[64][6];                // 0x990918
static int32 NumLinksToExteriorNodes;              // 0x990A98
static int32 aInteriorNodeLinkedToExterior[8];     // 0x990A9C
static CNodeAddress aExteriorNodeLinkedTo[8];      // 0x990ABC
static int32 ParkingNodeCounter;                   // 0x990ADC (name INFERENSI)

namespace {

constexpr float kInf = 999999.875f;
constexpr int32 kDatBase = 25511; // model id of region 0 (TERAMATI)

int32 ClampRegionCoord(float v) {
    // fcvtzs truncates toward zero; negatives become 0 (bic), >7 -> 7.
    int32 r = static_cast<int32>((v + 3000.0f) / 750.0f);
    if (r < 0)
        r = 0;
    if (r > 7)
        r = 7;
    return r;
}

// Node index range for type 0 (car) / 1 (ped). Other types are UB in
// the original (stale range); we return an empty range instead
// (deliberate deviation, BELUM TERBUKTI original behaviour).
void TypeRange(const CPathFind& pf, uint8 type, int32 region,
               int32& start, int32& end) {
    if (type == 0) {
        start = 0;
        end = pf.NumNodesCarNodes[region];
    } else if (type == 1) {
        start = pf.NumNodesCarNodes[region];
        end = pf.NumNodes[region];
    } else {
        start = end = 0;
    }
}

CPathNode* NodePtr(CPathFind& pf, CNodeAddress addr) {
    return &pf.pNodes[addr.Region][addr.Index];
}

float NodeX(const CPathNode& n) { return n.CoorsX * 0.125f; }
float NodeY(const CPathNode& n) { return n.CoorsY * 0.125f; }
float NodeZ(const CPathNode& n) { return n.CoorsZ * 0.125f; }

float Dist2D(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by;
    return std::sqrt(dx * dx + dy * dy);
}

void MarkRect(uint8* arr, int32 rx0, int32 rx1, int32 ry0, int32 ry1) {
    for (int32 rx = rx0; rx <= rx1; rx++)
        if (ry0 <= ry1)
            std::memset(&arr[rx * 8 + ry0], 1,
                        static_cast<std::size_t>(ry1 - ry0 + 1));
}

void MarkCircle(uint8* arr, float x, float y, float radius) {
    MarkRect(arr, ClampRegionCoord(x - radius), ClampRegionCoord(x + radius),
             ClampRegionCoord(y - radius), ClampRegionCoord(y + radius));
}

bool AreaLoaded(CPathFind& pf, float minX, float maxX, float minY,
                float maxY) {
    int32 rx0 = ClampRegionCoord(minX), rx1 = ClampRegionCoord(maxX);
    int32 ry0 = ClampRegionCoord(minY), ry1 = ClampRegionCoord(maxY);
    for (int32 rx = rx0; rx <= rx1; rx++)
        for (int32 ry = ry0; ry <= ry1; ry++)
            if (!pf.pNodes[rx + ry * 8])
                return false;
    return true;
}

float AngleDeg(CVector dir) { // dir already normalised by caller paths
    return std::atan2(-dir.x, dir.y) * 180.0f / 3.1415927410125732f;
}

} // namespace

void BitfieldError(char*, char*, int32) {} // 0x3DB3D4 empty

template <typename T>
void SwapEndianness(T*) {} // 0x3DB3D8 empty (CPathNode instantiation)
template void SwapEndianness<CPathNode>(CPathNode*);

void CPathFind::Init() { // 0x3DB3DC
    NumTempExternalNodes = 0;
    NumNodeSwitches = 0;
    bActiveRequestForRegions = false;
    for (int32 i = 0; i < 72; i++) {
        pNodes[i] = nullptr;
        pLinks[i] = nullptr;
        pAdjacentNodes[i] = nullptr;
        pAdjacentNodesDist[i] = nullptr;
        pAdjacentNodesFlags[i] = nullptr;
        pAdjacentLinks[i] = nullptr;
        pTNodes[i] = nullptr;
    }
    for (int32 i = 0; i < 8; i++)
        InteriorID[i] = 0xFFFFFFFFu;
}

void CPathFind::ReInit() { // 0x3DB450
    bActiveRequestForRegions = false;
    NumNodeSwitches = 0;
}

void CPathFind::ReleaseRequestedNodes() { // 0x3DB464
    bActiveRequestForRegions = false;
}

void CPathFind::PreparePathData() {} // 0x3DB470 empty

void CPathFind::LoadPathFindData(int32 region) { // 0x3DB474
    ext_TimerSuspend();
    std::sprintf(ext_gString, "data\\paths\\nodes%d.dat", region);
    RwStream* stream = ext_RwStreamOpen(2, 1, ext_gString);
    LoadPathFindData(stream, region);
    ext_RwStreamClose(stream, nullptr);
    ext_TimerResume();
}

void CPathFind::LoadPathFindData(RwStream* stream, int32 region) { // 0x3DB4EC
    ext_RwStreamReadInt32(stream, &NumNodes[region], 4);
    ext_RwStreamReadInt32(stream, &NumNodesCarNodes[region], 4);
    ext_RwStreamReadInt32(stream, &NumNodesPedNodes[region], 4);
    ext_RwStreamReadInt32(stream, &NumCarPathLinks[region], 4);
    ext_RwStreamReadInt32(stream, &NumAdjNodesOnList[region], 4);

    const int32 numNodes = NumNodes[region];
    if (numNodes != 0) {
        pNodes[region] = static_cast<CPathNode*>(
            ext_Malloc(static_cast<std::size_t>(numNodes) * 0x28));
        uint8* temp = static_cast<uint8*>(
            ext_Malloc(static_cast<std::size_t>(numNodes) * 0x1C));
        ext_RwStreamRead(stream, temp,
                         static_cast<uint32>(numNodes) * 0x1C);
        for (int32 i = 0; i < numNodes; i++) {
            const uint8* src = temp + i * 0x1C;
            uint8* dst = reinterpret_cast<uint8*>(&pNodes[region][i]);
            uint32 lo, hi;
            std::memcpy(&lo, src, 4);
            std::memcpy(&hi, src + 4, 4);
            uint64 p0 = lo, p1 = hi;
            std::memcpy(dst, &p0, 8);
            std::memcpy(dst + 8, &p1, 8);
            std::memcpy(dst + 0x10, src + 8, 0x10);
            std::memcpy(dst + 0x20, src + 0x18, 4);
        }
        std::free(temp); // original uses libc free here (quirk)
    } else {
        pNodes[region] =
            static_cast<CPathNode*>(ext_Malloc(0x28));
    }

    const int32 numLinks = NumCarPathLinks[region];
    if (numLinks != 0) {
        pLinks[region] = static_cast<CCarPathLink*>(
            ext_Malloc(static_cast<std::size_t>(numLinks) * 0xE));
        ext_RwStreamRead(stream, pLinks[region],
                         static_cast<uint32>(numLinks) * 0xE);
    } else {
        pLinks[region] = nullptr;
    }

    const int32 numAdj = NumAdjNodesOnList[region];
    if (numAdj != 0) {
        pAdjacentNodes[region] = static_cast<CNodeAddress*>(
            ext_Malloc(static_cast<std::size_t>(numAdj + 0xC0) * 4));
        pAdjacentLinks[region] = static_cast<CLinkAddress*>(
            ext_Malloc(static_cast<std::size_t>(numAdj) * 2));
        pAdjacentNodesDist[region] = static_cast<uint8*>(
            ext_Malloc(static_cast<std::size_t>(numAdj + 0xC0)));
        pAdjacentNodesFlags[region] = static_cast<uint8*>(
            ext_Malloc(static_cast<std::size_t>(numAdj + 0xC0)));
        ext_RwStreamRead(stream, pAdjacentNodes[region],
                         static_cast<uint32>(numAdj) * 4 + 0x300);
        ext_RwStreamRead(stream, pAdjacentLinks[region],
                         static_cast<uint32>(numAdj) * 2);
        ext_RwStreamRead(stream, pAdjacentNodesDist[region],
                         static_cast<uint32>(numAdj + 0xC0));
        ext_RwStreamRead(stream, pAdjacentNodesFlags[region],
                         static_cast<uint32>(numAdj + 0xC0));
    } else {
        pAdjacentNodes[region] = nullptr;
        pAdjacentLinks[region] = nullptr;
        pAdjacentNodesDist[region] = nullptr;
        pAdjacentNodesFlags[region] = nullptr;
    }

    for (int32 i = 0; i < numNodes; i++)
        pNodes[region][i].SwitchedOffOriginal =
            pNodes[region][i].SwitchedOff;

    for (int32 i = 0; i < NumNodeSwitches; i++) {
        const CNodesSwitchedOnOrOff& sw = NodeSwitches[i];
        SwitchRoadsOffInAreaForOneRegion(sw.MinX, sw.MaxX, sw.MinY,
                                         sw.MaxY, sw.MinZ, sw.MaxZ,
                                         sw.bOff, sw.bCars, region,
                                         false);
    }
    for (int32 i = 0; i < 16; i++) {
        OldAdjNodeIndex[region][i] = -1;
        NewAdjNodeIndex[region][i] = -1;
    }
}

void CPathFind::UnLoadPathFindData(int32 region) { // 0x3DBA68
    ext_Free(pNodes[region]);
    pNodes[region] = nullptr;
    ext_Free(pLinks[region]);
    pLinks[region] = nullptr;
    ext_Free(pAdjacentNodes[region]);
    pAdjacentNodes[region] = nullptr;
    ext_Free(pAdjacentLinks[region]);
    pAdjacentLinks[region] = nullptr;
    ext_Free(pAdjacentNodesDist[region]);
    pAdjacentNodesDist[region] = nullptr;
    ext_Free(pAdjacentNodesFlags[region]);
    pAdjacentNodesFlags[region] = nullptr;
    // pTNodes deliberately not freed (original).
}

void CPathFind::SwitchRoadsOffInAreaForOneRegion( // 0x3DB870
    float minX, float maxX, float minY, float maxY, float minZ,
    float maxZ, bool bOff, bool bCars, int32 region, bool bRestore) {
    if (!pNodes[region])
        return;
    int32 start, end;
    TypeRange(*this, bCars ? 0 : 1, region, start, end);
    for (int32 i = start; i < end; i++) {
        CPathNode* node = &pNodes[region][i];
        float x = NodeX(*node), y = NodeY(*node), z = NodeZ(*node);
        if (x < minX || x > maxX || y < minY || y > maxY || z < minZ ||
            z > maxZ)
            continue;
        if (node->SpecialFunction == 1 || node->SpecialFunction == 2)
            continue;
        if (bRestore ? (node->SwitchedOff == node->SwitchedOffOriginal)
                     : (node->SwitchedOff == bOff))
            continue;
        CPathNode* listA = nullptr;
        CPathNode* listB = nullptr;
        SwitchOffNodeAndNeighbours(node, &listA, &listB, bOff, bRestore);
        if (listA)
            SwitchOffNodeAndNeighbours(listA, &listA, nullptr, bOff,
                                       bRestore);
        if (listB)
            SwitchOffNodeAndNeighbours(listB, &listB, nullptr, bOff,
                                       bRestore);
    }
}

void CPathFind::ComputeRoute(const uint8 type, const CVector& from,
                             const CVector& to,
                             const CNodeAddress& fromNode,
                             CNodeRoute& route) { // 0x3DBB48
    CNodeAddress nodes[8];
    for (auto& n : nodes)
        n.Region = 0xFFFF;
    int16 count = 0;
    DoPathSearch(type, from, fromNode, to, nodes, &count, 8, nullptr,
                 kInf, nullptr, kInf, false, EmptyNodeAddress, false,
                 false);
    route.m_iRouteSize = 0;
    for (int32 i = 0; i < count && route.m_iRouteSize < 8; i++)
        route.m_routePoints[route.m_iRouteSize++] = nodes[i];
}

void CPathFind::AddNodeToList(CPathNode* node, int32 dist) { // 0x3DC83C
    int32 bucket = dist & 511;
    node->pNext = apHashTable[bucket];
    node->pPrevious =
        reinterpret_cast<CPathNode*>(&apHashTable[bucket]);
    if (apHashTable[bucket])
        apHashTable[bucket]->pPrevious = node;
    apHashTable[bucket] = node;
    node->DistanceToTarget = static_cast<int16>(dist);
    NodesOnListDuringPathfinding++;
}

void CPathFind::RemoveNodeFromList(CPathNode* node) { // 0x3DC874
    *reinterpret_cast<CPathNode**>(node->pPrevious) = node->pNext;
    if (node->pNext)
        node->pNext->pPrevious = node->pPrevious;
    NodesOnListDuringPathfinding--;
}

void CPathFind::DoPathSearch( // 0x3DBC30
    uint8 type, CVector from, CNodeAddress fromNode, CVector to,
    CNodeAddress* outNodes, int16* outCount, int32 maxNodes,
    float* outDist, float maxDist, CNodeAddress* pTargetNode,
    float targetDist, bool bOneWayCheck, CNodeAddress avoidNode,
    bool bAllowWater, bool bWater) {
    NodesOnListDuringPathfinding = 0;
    CNodeAddress targetAddr(0xFFFF, 0), fromAddr(0xFFFF, 0);
    if (pTargetNode && static_cast<int16>(pTargetNode->Region) != -1 &&
        pNodes[pTargetNode->Region])
        targetAddr = *pTargetNode;
    else
        targetAddr = FindNodeClosestToCoors(to, type, maxDist, false,
                                            false, false, bWater, false);
    auto failEarly = [&]() {
        *outCount = 0;
        if (outDist)
            *outDist = 100000.0f;
    };
    if (targetAddr.Region == 0xFFFF)
        return failEarly();
    if (static_cast<int16>(fromNode.Region) != -1 &&
        pNodes[fromNode.Region])
        fromAddr = fromNode;
    else
        fromAddr = FindNodeClosestToCoors(from, type, maxDist, false,
                                          false, false, bWater, false);
    if (fromAddr.Region == 0xFFFF)
        return failEarly();
    CPathNode* target = NodePtr(*this, targetAddr);
    CPathNode* fromPtr = NodePtr(*this, fromAddr);
    if (fromAddr == targetAddr) {
        *outCount = 0;
        if (outDist)
            *outDist = 0.0f;
        return;
    }
    if (target->Group != fromPtr->Group)
        return failEarly();

    std::memset(apHashTable, 0, sizeof(apHashTable));
    // AddNodeToList inlined for target, bucket 0 (original quirk:
    // NodesOnList incremented manually afterwards).
    target->pNext = nullptr;
    target->pPrevious = reinterpret_cast<CPathNode*>(&apHashTable[0]);
    apHashTable[0] = target;
    target->DistanceToTarget = 0;
    NodesOnListDuringPathfinding++;
    aNodesToBeCleared[0] = targetAddr;
    int32 clearCount = 1;

    bool found = false;
    int32 bucket = 0;
    while (true) {
        CPathNode* node = apHashTable[bucket & 511];
        while (node) {
            CPathNode* next = node->pNext;
            int32 region = node->Address.Region;
            for (int32 i = 0; i < node->NumberAdjNodes; i++) {
                int32 idx = node->IndexAdjacentNodes + i;
                CNodeAddress adjAddr = pAdjacentNodes[region][idx];
                if (!pNodes[adjAddr.Region])
                    continue;
                if (bOneWayCheck) {
                    CLinkAddress link = pAdjacentLinks[region][idx];
                    if (pNodes[link.GetRegion()]) {
                        CCarPathLink* lp =
                            &pLinks[link.GetRegion()][link.GetIndex()];
                        int32 lanes = (lp->Node1 == adjAddr)
                                          ? lp->LanesFro
                                          : lp->LanesTo;
                        if (lanes == 0)
                            continue;
                    }
                }
                if (adjAddr == avoidNode)
                    continue;
                CPathNode* adj = NodePtr(*this, adjAddr);
                if (!bAllowWater && node->WaterNode != adj->WaterNode)
                    continue;
                int32 dist = pAdjacentNodesDist[region][idx] +
                             node->DistanceToTarget;
                if (dist >= adj->DistanceToTarget)
                    continue;
                if (adj->DistanceToTarget != 0x7FFE) {
                    RemoveNodeFromList(adj);
                } else if (clearCount <= 4999) {
                    aNodesToBeCleared[clearCount++] = adjAddr;
                }
                AddNodeToList(adj, dist);
                adj->DistanceToTarget = static_cast<int16>(dist);
            }
            if (node == fromPtr)
                found = true;
            RemoveNodeFromList(node);
            node = next;
        }
        if (found)
            break;
        if (NodesOnListDuringPathfinding == 0)
            goto fail;
        bucket++;
        if (static_cast<float>(bucket) > targetDist)
            goto fail;
        if (clearCount >= 4950)
            goto fail;
    }
    {
        *outCount = 0;
        if (outDist)
            *outDist = static_cast<float>(fromPtr->DistanceToTarget);
        if (outNodes && *outCount < maxNodes)
            outNodes[(*outCount)++] = fromAddr;
        else if (outNodes)
            (*outCount)++;
        CPathNode* cur = fromPtr;
        while (cur != target && *outCount < maxNodes) {
            bool advanced = false;
            int32 region = cur->Address.Region;
            for (int32 i = 0; i < cur->NumberAdjNodes; i++) {
                int32 idx = cur->IndexAdjacentNodes + i;
                CNodeAddress adjAddr = pAdjacentNodes[region][idx];
                if (!pNodes[adjAddr.Region])
                    continue;
                CPathNode* adj = NodePtr(*this, adjAddr);
                if (cur->DistanceToTarget -
                        pAdjacentNodesDist[region][idx] ==
                    adj->DistanceToTarget) {
                    if (outNodes)
                        outNodes[*outCount] = adjAddr;
                    (*outCount)++;
                    cur = adj;
                    advanced = true;
                    break;
                }
            }
            if (!advanced)
                break; // original would spin; deviation noted
        }
        for (int32 i = 0; i < clearCount; i++)
            NodePtr(*this, aNodesToBeCleared[i])->DistanceToTarget =
                0x7FFE;
        return;
    }
fail:
    *outCount = 0;
    for (int32 i = 0; i < clearCount; i++)
        NodePtr(*this, aNodesToBeCleared[i])->DistanceToTarget = 0x7FFE;
    // outDist deliberately not set on this path (original).
}

void CPathFind::RemoveBadStartNode(CVector coors, CNodeAddress* nodes,
                                   int16* count) { // 0x3DC8A0
    if (*count < 2)
        return;
    if (!pNodes[nodes[0].Region] || !pNodes[nodes[1].Region])
        return;
    CPathNode* a = NodePtr(*this, nodes[0]);
    CPathNode* b = NodePtr(*this, nodes[1]);
    float dot = (NodeX(*a) - coors.x) * (NodeX(*b) - coors.x) +
                (NodeY(*a) - coors.y) * (NodeY(*b) - coors.y);
    if (dot >= 0.0f)
        return;
    (*count)--;
    for (int32 i = 0; i < *count; i++)
        nodes[i] = nodes[i + 1];
}

void CPathFind::CountFloodFillGroups(uint8 type) { // 0x3DC970
    for (int32 region = 0; region < 64; region++) {
        int32 start, end;
        TypeRange(*this, type, region, start, end);
        for (int32 i = start; i < end; i++)
            pNodes[region][i].Group = 0;
    }
    int32 group = 1;
    while (true) {
        CPathNode* seed = nullptr;
        for (int32 region = 0; region < 64 && !seed; region++) {
            if (!pNodes[region])
                continue;
            int32 start, end;
            TypeRange(*this, type, region, start, end);
            for (int32 i = start; i < end; i++)
                if (pNodes[region][i].Group == 0) {
                    seed = &pNodes[region][i];
                    break;
                }
        }
        if (!seed)
            break;
        uint8 groupByte = (group % 256 == 0)
                              ? static_cast<uint8>(0x80)
                              : static_cast<uint8>(group);
        seed->Group = static_cast<uint8>(group);
        seed->pNext = nullptr;
        CPathNode* stack = seed;
        while (stack) {
            CPathNode* node = stack;
            stack = node->pNext;
            int32 region = node->Address.Region;
            for (int32 i = 0; i < node->NumberAdjNodes; i++) {
                CNodeAddress adjAddr =
                    pAdjacentNodes[region][node->IndexAdjacentNodes + i];
                CPathNode* adj = NodePtr(*this, adjAddr);
                if (adj->Group == 0) {
                    adj->Group = groupByte;
                    adj->pNext = stack;
                    stack = adj;
                }
            }
        }
        group++;
    }
}

void CPathFind::CheckGrid() {} // 0x3DCB40 debug-stripped no-op

void CPathFind::FindNextNodeWandering(uint8 type, CVector coors,
                                      CNodeAddress* pFrom,
                                      CNodeAddress* pTo, uint8 dir,
                                      uint8* pDirOut) { // 0x3DCBA8
    CNodeAddress oldFrom(0xFFFF, 0);
    CNodeAddress current(0xFFFF, 0);
    bool haveCurrent = false;
    if (pFrom && pFrom->Region != 0xFFFF) {
        oldFrom = *pFrom;
        if (!pNodes[pFrom->Region]) {
            pTo->Region = 0xFFFF;
            *pDirOut = 0;
            return;
        }
        CPathNode* node = NodePtr(*this, *pFrom);
        float dx = coors.x - NodeX(*node), dy = coors.y - NodeY(*node),
              dz = coors.z - NodeZ(*node);
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        float thresh = node->Width * 0.125f;
        if (thresh < 7.0f)
            thresh = 7.0f;
        if (dist <= thresh) {
            current = *pFrom;
            haveCurrent = true;
        }
    }
    if (!haveCurrent)
        current = FindNodeClosestToCoors(coors, type, kInf, false, false,
                                         false, false, false);
    if (current.Region == 0xFFFF || !pNodes[current.Region]) {
        *pTo = CNodeAddress(0xFFFF, current.Index);
        *pDirOut = 0;
        return;
    }
    CPathNode* cur = NodePtr(*this, current);
    float angle = dir * 0.78539819f;
    float cosA = std::cos(angle), sinA = std::sin(angle);
    float bestScore = -999999.0f;
    bool found = false;
    int32 region = current.Region;
    for (int32 i = 0; i < cur->NumberAdjNodes; i++) {
        CNodeAddress adjAddr =
            pAdjacentNodes[region][cur->IndexAdjacentNodes + i];
        if (!pNodes[adjAddr.Region])
            continue;
        CPathNode* adj = NodePtr(*this, adjAddr);
        if (!cur->SwitchedOff && adj->SwitchedOff)
            continue;
        if (!cur->DontWanderHere && adj->DontWanderHere)
            continue;
        float dx = NodeX(*adj) - NodeX(*cur);
        float dy = NodeY(*adj) - NodeY(*cur);
        float len = std::sqrt(dx * dx + dy * dy);
        float ndx = len > 0 ? dx / len : dx;
        float ndy = len > 0 ? dy / len : dy;
        float score = cosA * ndy + sinA * ndx;
        if (score < bestScore)
            continue;
        bestScore = score;
        *pTo = adjAddr;
        found = true;
        // Octant table TERAMATI, incl. dx>=0,dy<=0 -> 4 quirk.
        uint8 oct;
        if (dx < 0) {
            if (2 * std::fabs(dy) < -dx)
                oct = 6;
            else if (dy > -2 * dx)
                oct = 0;
            else if (dy < 2 * dx)
                oct = 4;
            else
                oct = dy > 0 ? 7 : 5;
        } else {
            if (dx > 2 * std::fabs(dy))
                oct = 2;
            else if (dy > 2 * dx)
                oct = 0;
            else if (dy < -2 * dx)
                oct = 4;
            else
                oct = dy > 0 ? 1 : 4;
        }
        *pDirOut = oct;
    }
    *pFrom = current;
    if (!found || pTo->Region == 0xFFFF) {
        *pTo = CNodeAddress(0xFFFF, current.Index);
        *pDirOut = 0;
        return;
    }
    if (*pTo == oldFrom && oldFrom.Region != 0xFFFF &&
        pNodes[oldFrom.Region]) {
        CPathNode* old = NodePtr(*this, oldFrom);
        for (int32 i = 0; i < old->NumberAdjNodes; i++) {
            CNodeAddress adjAddr = pAdjacentNodes[oldFrom.Region]
                                                 [old->IndexAdjacentNodes + i];
            if (pNodes[adjAddr.Region]) {
                *pTo = adjAddr;
                break;
            }
        }
    }
}

uint8 CPathFind::GeneratePedCreationCoors( // 0x3DCFCC
    float x, float y, float minDist, float dist, float farMin,
    float farMax, CVector* pCoors, CNodeAddress* pFrom,
    CNodeAddress* pTo, float* pDist, bool bAllowSwitchedOff,
    CMatrix* pMatrix) {
    int32 densityThreshold =
        static_cast<int32>(15.0f * ((std::rand() & 0xFFFF) / 65536.0f));
    int32 region = FindRegionForCoors(x, y);
    for (int32 attempt = 0; attempt < 300; attempt++) {
        if (!pNodes[region] || NumNodesPedNodes[region] == 0)
            continue;
        int32 nodeIdx = NumNodesCarNodes[region] +
                        std::rand() % NumNodesPedNodes[region];
        CPathNode* node = &pNodes[region][nodeIdx];
        float ndx = x - NodeX(*node), ndy = y - NodeY(*node);
        float distNodeSq = ndx * ndx + ndy * ndy;
        float lim = dist + 30.0f;
        if (distNodeSq >= lim * lim)
            continue;
        if (densityThreshold >= node->Density)
            continue;
        if (node->NumberAdjNodes == 0)
            continue;
        for (int32 i = 0; i < node->NumberAdjNodes; i++) {
            int32 idx = node->IndexAdjacentNodes + i;
            if (pAdjacentNodesFlags[region][idx] & 1)
                continue;
            CNodeAddress adjAddr = pAdjacentNodes[region][idx];
            if (adjAddr.Region > 63 || !pNodes[adjAddr.Region])
                continue;
            CPathNode* adj = NodePtr(*this, adjAddr);
            if (node->SwitchedOff && !bAllowSwitchedOff)
                continue;
            if (adj->SwitchedOff && !bAllowSwitchedOff)
                continue;
            if (densityThreshold >= adj->Density)
                continue;
            float distNode = std::sqrt(distNodeSq);
            float distAdj = Dist2D(x, y, NodeX(*adj), NodeY(*adj));
            if (distNode >= dist && distAdj >= dist)
                continue;
            for (int32 inner = 0; inner < 5; inner++) {
                float t = (std::rand() & 0xFF) / 256.0f;
                *pDist = t;
                CVector point(NodeX(*node) + (NodeX(*adj) - NodeX(*node)) * t,
                              NodeY(*node) + (NodeY(*adj) - NodeY(*node)) * t,
                              NodeZ(*node) + (NodeZ(*adj) - NodeZ(*node)) * t);
                float d = Dist2D(x, y, point.x, point.y);
                bool visible;
                if (pMatrix) {
                    CVector tr = point;
                    ext_RwV3dTransformPoints(&tr, &tr, 1, pMatrix);
                    visible = true;
                    if (tr.y + 2.0f < ext_NearClipZ)
                        visible = false;
                    else if (tr.y - 2.0f > ext_FarClipZ)
                        visible = false;
                    else {
                        auto plane = [&](int32 off) {
                            float a, b;
                            std::memcpy(&a, ext_TheCamera + off, 4);
                            std::memcpy(&b, ext_TheCamera + off + 4, 4);
                            return a * tr.x + b * tr.y;
                        };
                        // Plane offsets TERAMATI 0xB50/0xB5C/0xB6C;
                        // exact pairing INFERENSI.
                        if (plane(0xB50) > 2.0f || plane(0xB5C) > 2.0f)
                            visible = false;
                        else {
                            float a, b;
                            std::memcpy(&a, ext_TheCamera + 0xB6C, 4);
                            std::memcpy(&b, ext_TheCamera + 0xB70, 4);
                            if (a * tr.y + b * tr.z > 2.0f)
                                visible = false;
                        }
                    }
                } else {
                    visible = ext_IsSphereVisible(ext_TheCamera, point,
                                                  2.0f);
                }
                bool accept =
                    (d < 2.0f * dist && d > minDist && visible) ||
                    (d > farMin && d < farMax && !visible &&
                     (std::rand() & 2) == 0);
                if (!accept)
                    continue;
                *pFrom = node->Address;
                *pTo = adjAddr;
                *pCoors = point;
                bool found = false;
                float gz = ext_FindGroundZ(point.x, point.y,
                                           point.z + 2.0f, &found,
                                           nullptr);
                if (!found)
                    continue;
                if (std::fabs(gz - point.z) > 3.0f)
                    return 0;
                pCoors->z = gz;
                return 1;
            }
        }
    }
    return 0;
}

int32 CPathFind::FindRegionForCoors(float x, float y) { // 0x3DD5A4
    return ClampRegionCoord(x) + ClampRegionCoord(y) * 8;
}

bool CPathFind::GeneratePedCreationCoors_Interior( // 0x3DD5F0
    float x, float y, CVector* pCoors, CNodeAddress* pFrom,
    CNodeAddress* pTo, float* pDist) {
    (void)pFrom;
    (void)pTo; // deliberately not written (original)
    int32 region = FindRegionForCoors(x, y);
    for (int32 attempt = 0; attempt < 200; attempt++) {
        if (!pNodes[region] || NumNodesPedNodes[region] == 0)
            continue;
        int32 nodeIdx = NumNodesCarNodes[region] +
                        std::rand() % NumNodesPedNodes[region];
        CPathNode* node = &pNodes[region][nodeIdx];
        if (NodeZ(*node) <= 900.0f)
            continue;
        float ndx = x - NodeX(*node), ndy = y - NodeY(*node);
        if (ndx * ndx + ndy * ndy >= 2500.0f)
            continue;
        if (node->NumberAdjNodes == 0)
            continue;
        for (int32 i = 0; i < node->NumberAdjNodes; i++) {
            CNodeAddress adjAddr =
                pAdjacentNodes[region][node->IndexAdjacentNodes + i];
            if (adjAddr.Region > 63 || !pNodes[adjAddr.Region])
                continue;
            CPathNode* adj = NodePtr(*this, adjAddr);
            for (int32 inner = 0; inner < 5; inner++) {
                float t = (std::rand() & 0xFF) / 256.0f;
                *pDist = t;
                CVector point(NodeX(*node) + (NodeX(*adj) - NodeX(*node)) * t,
                              NodeY(*node) + (NodeY(*adj) - NodeY(*node)) * t,
                              NodeZ(*node) + (NodeZ(*adj) - NodeZ(*node)) * t);
                *pCoors = point;
                bool found = false;
                float gz = ext_FindGroundZ(point.x, point.y,
                                           point.z + 2.0f, &found,
                                           nullptr);
                if (found && std::fabs(gz - point.z) < 3.0f) {
                    pCoors->z = gz;
                    return true;
                }
            }
        }
    }
    return false;
}

bool CPathFind::TestCoorsCloseness(CVector coors, uint8 type,
                                   CVector target) { // 0x3DD91C
    float dist = 0.0f;
    DoPathSearch(type, target, CNodeAddress(0xFFFF, 0), coors, nullptr,
                 &DummyResult2, 0, &dist, 50.0f, nullptr, 100.0f, false,
                 EmptyNodeAddress, false, false);
    return dist < 100.0f;
}

float CPathFind::CalcRoadDensity(float x, float y) { // 0x3DD9BC
    float sum = 0.0f;
    for (int32 region = 0; region < 64; region++) {
        if (!pNodes[region])
            continue;
        for (int32 i = 0; i < NumNodesCarNodes[region]; i++) {
            CPathNode* node = &pNodes[region][i];
            if (std::fabs(x - NodeX(*node)) >= 80.0f ||
                std::fabs(y - NodeY(*node)) >= 80.0f)
                continue;
            for (int32 j = 0; j < node->NumberAdjNodes; j++) {
                int32 idx = node->IndexAdjacentNodes + j;
                CNodeAddress adjAddr = pAdjacentNodes[region][idx];
                CLinkAddress link = pAdjacentLinks[region][idx];
                if (!pNodes[adjAddr.Region] ||
                    !pNodes[link.GetRegion()])
                    continue;
                CPathNode* adj = NodePtr(*this, adjAddr);
                CCarPathLink* lp =
                    &pLinks[link.GetRegion()][link.GetIndex()];
                float d = Dist2D(NodeX(*node), NodeY(*node),
                                 NodeX(*adj), NodeY(*adj));
                sum += d * lp->LanesTo + d * lp->LanesFro;
            }
        }
    }
    return sum / 2500.0f;
}

float CPathFind::CalcDistToAnyConnectingLinks(CPathNode* node,
                                              CVector coors) { // 0x3DDB48
    float best = 1000.0f; // TERAMATI r17 orig empty=999.999939
    CVector nodeCoors(NodeX(*node), NodeY(*node), NodeZ(*node));
    int32 region = node->Address.Region;
    for (int32 i = 0; i < node->NumberAdjNodes; i++) {
        CNodeAddress adjAddr =
            pAdjacentNodes[region][node->IndexAdjacentNodes + i];
        if (!pNodes[adjAddr.Region])
            continue;
        CPathNode* adj = NodePtr(*this, adjAddr);
        CVector adjCoors(NodeX(*adj), NodeY(*adj), NodeZ(*adj));
        float d = ext_DistToLineSqr(&nodeCoors, &adjCoors, &coors);
        if (d < best)
            best = d;
    }
    if (best == 1000.0f)
        return 1000.0f;
    return std::sqrt(best);
}

void CPathFind::FindNodeClosestInRegion( // 0x3DDC88
    CNodeAddress* result, uint16 region, CVector coors, uint8 type,
    float* dist, bool bAvoidSwitchedOff, bool bAvoidAlreadyFound,
    bool bWater, bool /*bUnk*/) {
    if (!pNodes[region])
        return;
    int32 start, end;
    TypeRange(*this, type, region, start, end);
    for (int32 i = start; i < end; i++) {
        CPathNode* node = &pNodes[region][i];
        if (bAvoidSwitchedOff && node->SwitchedOff)
            continue;
        if (bAvoidAlreadyFound && node->AlreadyFound)
            continue;
        if (static_cast<bool>(node->WaterNode) != bWater)
            continue;
        float approx = (std::fabs(coors.x - NodeX(*node)) +
                        std::fabs(coors.y - NodeY(*node)) +
                        3.0f * std::fabs(coors.z - NodeZ(*node))) *
                       0.3f;
        if (approx >= *dist)
            continue;
        float real = CalcDistToAnyConnectingLinks(node, coors) * 0.2f +
                     approx;
        if (real < *dist) {
            *dist = real;
            *result = CNodeAddress(region, static_cast<uint16>(i));
        }
    }
}

CNodeAddress CPathFind::FindNodeClosestToCoors( // 0x3DC270
    CVector coors, uint8 type, float maxDist, bool bAvoidSwitchedOff,
    bool /*bUnused*/, bool bAvoidAlreadyFound, bool bWater,
    bool bSkipInterior) {
    int32 rx = ClampRegionCoord(coors.x);
    int32 ry = ClampRegionCoord(coors.y);
    float cellMinX = rx * 750.0f - 3000.0f;
    float cellMinY = ry * 750.0f - 3000.0f;
    float distToEdge = coors.x - cellMinX;
    distToEdge = std::fmin(distToEdge, cellMinX + 750.0f - coors.x);
    distToEdge = std::fmin(distToEdge, coors.y - cellMinY);
    distToEdge = std::fmin(distToEdge, cellMinY + 750.0f - coors.y);
    CNodeAddress result(0xFFFF, 0);
    float best = maxDist;
    FindNodeClosestInRegion(&result, static_cast<uint16>(rx + ry * 8),
                            coors, type, &best, bAvoidSwitchedOff,
                            bAvoidAlreadyFound, bWater, false);
    if (best > distToEdge) {
        for (int32 ring = 1; ring <= 4; ring++) {
            // Perimeter; top corners (rx+-ring, ry-ring) never searched
            // (original quirk). Order INFERENSI.
            for (int32 y = ry - ring + 1; y <= ry + ring; y++) {
                if (y < 0 || y > 7)
                    continue;
                if (rx - ring >= 0)
                    FindNodeClosestInRegion(
                        &result,
                        static_cast<uint16>((rx - ring) + y * 8), coors,
                        type, &best, bAvoidSwitchedOff,
                        bAvoidAlreadyFound, bWater, false);
                if (rx + ring <= 7)
                    FindNodeClosestInRegion(
                        &result,
                        static_cast<uint16>((rx + ring) + y * 8), coors,
                        type, &best, bAvoidSwitchedOff,
                        bAvoidAlreadyFound, bWater, false);
            }
            for (int32 x = rx - ring + 1; x <= rx + ring - 1; x++) {
                if (x < 0 || x > 7)
                    continue;
                if (ry - ring >= 0)
                    FindNodeClosestInRegion(
                        &result,
                        static_cast<uint16>(x + (ry - ring) * 8), coors,
                        type, &best, bAvoidSwitchedOff,
                        bAvoidAlreadyFound, bWater, false);
                if (ry + ring <= 7)
                    FindNodeClosestInRegion(
                        &result,
                        static_cast<uint16>(x + (ry + ring) * 8), coors,
                        type, &best, bAvoidSwitchedOff,
                        bAvoidAlreadyFound, bWater, false);
            }
            distToEdge += 750.0f;
            if (best < distToEdge)
                break;
        }
    }
    if (!bSkipInterior)
        for (int32 region = 64; region < 72; region++)
            FindNodeClosestInRegion(&result, static_cast<uint16>(region),
                                    coors, type, &best,
                                    bAvoidSwitchedOff,
                                    bAvoidAlreadyFound, bWater, false);
    return result;
}

int32 CPathFind::FindXRegionForCoors(float x) { // 0x3DDE7C
    return ClampRegionCoord(x);
}
int32 CPathFind::FindYRegionForCoors(float y) { // 0x3DDEAC
    return ClampRegionCoord(y);
}
float CPathFind::FindXCoorsForRegion(int32 region) { // 0x3DDEDC
    return region * 750.0f - 3000.0f;
}
float CPathFind::FindYCoorsForRegion(int32 region) { // 0x3DDEF8
    return region * 750.0f - 3000.0f;
}

namespace {
void ClearAlreadyFound(CPathFind& pf, uint8 type) {
    for (int32 region = 0; region < 72; region++) {
        if (!pf.pNodes[region])
            continue;
        int32 start, end;
        TypeRange(pf, type, region, start, end);
        for (int32 i = start; i < end; i++)
            pf.pNodes[region][i].AlreadyFound = 0;
    }
}
} // namespace

CNodeAddress CPathFind::FindNthNodeClosestToCoors( // 0x3DDF14
    CVector coors, uint8 type, float maxDist, bool bAvoidSwitchedOff,
    bool /*bUnused*/, int32 nth, bool bWater, bool bSkipInterior,
    CNodeAddress* pResult) {
    ClearAlreadyFound(*this, type);
    CNodeAddress result(0xFFFF, 0);
    for (int32 i = 0; i < nth; i++) {
        result = FindNodeClosestToCoors(coors, type, maxDist,
                                        bAvoidSwitchedOff, false, true,
                                        bWater, bSkipInterior);
        if (pResult)
            *pResult = result;
        if (result.Region == 0xFFFF)
            return result;
        NodePtr(*this, result)->AlreadyFound = 1;
    }
    return FindNodeClosestToCoors(coors, type, maxDist,
                                  bAvoidSwitchedOff, false, true, bWater,
                                  false);
}

void CPathFind::Find2NodesForCarCreation(CVector coors,
                                         CNodeAddress* pFrom,
                                         CNodeAddress* pTo,
                                         bool bAvoidSwitchedOff) { // 0x3DE0FC
    ClearAlreadyFound(*this, 0);
    CNodeAddress cand[4];
    for (auto& c : cand)
        c = CNodeAddress(0xFFFF, 0);
    for (int32 i = 0; i < 4; i++) {
        cand[i] = FindNodeClosestToCoors(coors, 0, kInf,
                                         bAvoidSwitchedOff, false, true,
                                         false, true);
        if (cand[i].Region != 0xFFFF)
            NodePtr(*this, cand[i])->AlreadyFound = 1;
    }
    if (cand[0].Region == 0xFFFF) {
        pFrom->Region = 0xFFFF;
        pTo->Region = 0xFFFF;
        return;
    }
    *pFrom = cand[0];
    for (int32 i = 1; i < 4; i++) {
        if (cand[i].Region == 0xFFFF)
            continue;
        // These2NodesAreAdjacent uses ThePaths global (quirk).
        if (!These2NodesAreAdjacent(cand[0], cand[i])) {
            *pTo = cand[i];
            return;
        }
    }
    // All adjacent/empty: pTo untouched (original).
}

void CPathFind::RecordNodesClosestToCoors( // 0x3DE598
    CVector coors, uint8 type, int32 num, CNodeAddress* results,
    float maxDist, bool bAvoidSwitchedOff, bool /*bUnused*/, bool bWater,
    bool bSkipInterior) {
    ClearAlreadyFound(*this, type);
    for (int32 i = 0; i < num; i++) {
        CNodeAddress r = FindNodeClosestToCoors(
            coors, type, maxDist, bAvoidSwitchedOff, false, true, bWater,
            bSkipInterior);
        if (r.Region == 0xFFFF)
            break;
        NodePtr(*this, r)->AlreadyFound = 1;
        *results++ = r;
    }
}

bool CPathFind::These2NodesAreAdjacent(CNodeAddress a,
                                       CNodeAddress b) { // 0x3DE74C
    // Uses ThePaths global, not this (original quirk).
    CPathNode* node = &ThePaths.pNodes[a.Region][a.Index];
    for (int32 i = 0; i < node->NumberAdjNodes; i++)
        if (ThePaths.pAdjacentNodes[a.Region]
                                   [node->IndexAdjacentNodes + i] == b)
            return true;
    return false;
}

int32 CPathFind::RecordNodesInCircle( // 0x3DE7D4
    const CVector& coors, float radius, uint8 type, int32 num,
    CNodeAddress* results, bool bAvoidSwitchedOff, bool /*bUnused*/,
    bool bAvoidAlreadyFound, bool bWater, bool /*bUnused2*/) {
    int32 count = 0;
    float radiusSq = radius * radius;
    for (int32 region = 0; region < 72; region++) {
        if (!pNodes[region])
            continue;
        int32 start, end;
        TypeRange(*this, type, region, start, end);
        for (int32 i = start; i < end; i++) {
            CPathNode* node = &pNodes[region][i];
            if (bAvoidSwitchedOff && node->SwitchedOff)
                goto check;
            if (bAvoidAlreadyFound && node->AlreadyFound)
                goto check;
            if (static_cast<bool>(node->WaterNode) != bWater)
                goto check;
            {
                float dx = coors.x - NodeX(*node);
                float dy = coors.y - NodeY(*node);
                float dz = coors.z - NodeZ(*node);
                if (dx * dx + dy * dy + dz * dz < radiusSq)
                    results[count++] =
                        CNodeAddress(static_cast<uint16>(region),
                                     static_cast<uint16>(i));
            }
        check:
            if (count == num)
                return count;
        }
    }
    return count;
}

CNodeAddress CPathFind::FindNodeClosestToCoorsFavourDirection( // 0x3DE940
    CVector coors, uint8 type, float dirX, float dirY) {
    float len = std::sqrt(dirX * dirX + dirY * dirY);
    if (len == 0.0f) {
        dirX = 1.0f;
    } else {
        dirX /= len;
        dirY /= len;
    }
    CNodeAddress result(0xFFFF, 1); // INFERENSI r17 orig empty=0x1FFFF
    float best = 10000.0f;
    for (int32 region = 0; region < 72; region++) {
        if (!pNodes[region])
            continue;
        int32 start, end;
        TypeRange(*this, type, region, start, end);
        for (int32 i = start; i < end; i++) {
            CPathNode* node = &pNodes[region][i];
            float dx = coors.x - NodeX(*node);
            float dy = coors.y - NodeY(*node);
            float dz = coors.z - NodeZ(*node);
            float manhattan =
                std::fabs(dx) + std::fabs(dy) + 3.0f * std::fabs(dz);
            if (manhattan >= best)
                continue;
            float len2 = std::sqrt(dx * dx + dy * dy);
            float ux = len2 == 0 ? 1.0f : dx / len2;
            float uy = len2 == 0 ? 0.0f : dy / len2;
            float score = manhattan + (dirX * ux + dirY * uy - 1.0f) *
                                          -20.0f;
            if (score < best) {
                best = score;
                result = CNodeAddress(static_cast<uint16>(region),
                                      static_cast<uint16>(i));
            }
        }
    }
    return result;
}

void CPathFind::FindNodePairClosestToCoors( // 0x3DEAB0
    CVector coors, uint8 type, CNodeAddress* pFrom, CNodeAddress* pTo,
    float* pAngle, float minLinkLen, float maxDist,
    bool bAvoidSwitchedOff, bool /*bUnused*/, bool bWater) {
    float best = 10000.0f;
    CNodeAddress bestFrom(0xFFFF, 0), bestTo(0xFFFF, 0);
    for (int32 region = 0; region < 72; region++) {
        if (!pNodes[region])
            continue;
        int32 start, end;
        TypeRange(*this, type, region, start, end);
        for (int32 i = start; i < end; i++) {
            CPathNode* node = &pNodes[region][i];
            if (bAvoidSwitchedOff && node->SwitchedOff)
                continue;
            if (static_cast<bool>(node->WaterNode) != bWater)
                continue;
            float manhattan =
                std::fabs(NodeX(*node) - coors.x) +
                std::fabs(NodeY(*node) - coors.y) +
                3.0f * std::fabs(NodeZ(*node) - coors.z);
            if (manhattan >= best)
                continue;
            for (int32 j = 0; j < node->NumberAdjNodes; j++) {
                CNodeAddress adjAddr =
                    pAdjacentNodes[region][node->IndexAdjacentNodes + j];
                if (!pNodes[adjAddr.Region])
                    continue;
                CPathNode* adj = NodePtr(*this, adjAddr);
                if (bAvoidSwitchedOff && adj->SwitchedOff)
                    continue;
                if (static_cast<bool>(adj->WaterNode) != bWater)
                    continue;
                float dx = NodeX(*adj) - NodeX(*node);
                float dy = NodeY(*adj) - NodeY(*node);
                float dz = NodeZ(*adj) - NodeZ(*node);
                if (std::sqrt(dx * dx + dy * dy + dz * dz) <= minLinkLen)
                    continue;
                // Last passing adj wins for this node (original).
                best = manhattan;
                bestFrom = CNodeAddress(static_cast<uint16>(region),
                                        static_cast<uint16>(i));
                bestTo = adjAddr;
            }
        }
    }
    if (best >= maxDist) {
        pFrom->Region = 0xFFFF;
        pTo->Region = 0xFFFF;
        *pAngle = 0.0f;
        return;
    }
    *pFrom = bestFrom;
    *pTo = bestTo;
    CPathNode* from = NodePtr(*this, bestFrom);
    CPathNode* to = NodePtr(*this, bestTo);
    CVector dir(NodeX(*from) - NodeX(*to), NodeY(*from) - NodeY(*to),
                0.0f);
    dir.Normalise();
    *pAngle = AngleDeg(dir);
}

float CPathFind::FindNodeOrientationForCarPlacement(
    CNodeAddress addr) { // 0x3DEDD4
    if (!pNodes[addr.Region])
        return 0.0f;
    CPathNode* node = NodePtr(*this, addr);
    if (node->NumberAdjNodes == 0)
        return 0.0f;
    int32 adjIdx = 0;
    if ((node->NumberAdjNodes & 0xE) != 0) {
        adjIdx = node->NumberAdjNodes - 1;
        for (int32 i = 0; i < node->NumberAdjNodes - 1; i++) {
            CLinkAddress link =
                pAdjacentLinks[addr.Region][node->IndexAdjacentNodes + i];
            if (!pNodes[link.GetRegion()])
                continue;
            CCarPathLink* lp =
                &pLinks[link.GetRegion()][link.GetIndex()];
            int32 lanes =
                (lp->Node1 == addr) ? lp->LanesFro : lp->LanesTo;
            if (lanes != 0) {
                adjIdx = i;
                break;
            }
        }
    }
    CNodeAddress adjAddr =
        pAdjacentNodes[addr.Region][node->IndexAdjacentNodes + adjIdx];
    if (!pNodes[adjAddr.Region])
        return 0.0f;
    CPathNode* adj = NodePtr(*this, adjAddr);
    CVector dir(NodeX(*adj) - NodeX(*node), NodeY(*adj) - NodeY(*node),
                0.0f);
    dir.Normalise();
    return AngleDeg(dir);
}

float CPathFind::FindNodeOrientationForCarPlacementFacingDestination(
    CNodeAddress, float, float, bool) { // 0x3DEF70
    return 0.0f;
}

void CPathFind::AllocatePathFindInfoMem() {} // 0x3DEF78 empty
void CPathFind::StoreNodeInfoCar(int16, int16, int8, int8, int16, int16,
                                 int16, float, int8, int8, bool, bool,
                                 uint8, bool, bool, uint8, uint8) {}
void CPathFind::StoreNodeInfoPed(int16, int16, int8, int8, int16, int16,
                                 int16, float, bool, uint8, bool,
                                 uint8) {}
void CPathFind::StoreDetachedNodeInfoPed(int32, int8, int32, float,
                                         float, float, float, bool, bool,
                                         bool, uint8, bool, uint8,
                                         bool) {}
void CPathFind::StoreDetachedNodeInfoCar(int32, int8, int32, float,
                                         float, float, float, int8, int8,
                                         bool, bool, uint8, bool, bool,
                                         uint8, bool, uint8) {}
void CPathFind::RegisterMarker(CVector*) {} // 0x3DEF8C empty

bool CPathFind::ThisNodeWillLeadIntoADeadEnd(CPathNode* node,
                                             CPathNode* from) { // 0x3DEF90
    while (true) {
        CPathNode* next = nullptr;
        int32 region = node->Address.Region;
        for (int32 i = 0; i < node->NumberAdjNodes; i++) {
            // Adj list from ThePaths, node ptrs from this (quirk).
            CNodeAddress adjAddr = ThePaths.pAdjacentNodes[region]
                [node->IndexAdjacentNodes + i];
            if (!pNodes[adjAddr.Region])
                continue;
            CPathNode* adj = NodePtr(*this, adjAddr);
            if (adj == from)
                continue;
            if (adj->SpecialFunction >= 1 && adj->SpecialFunction <= 11)
                continue;
            if (next)
                return false;
            next = adj;
        }
        if (!next)
            return true;
        from = node;
        node = next;
    }
}

void CPathFind::SwitchRoadsOffInArea(float minX, float maxX, float minY,
                                     float maxY, float minZ, float maxZ,
                                     bool bOff, bool bCars,
                                     bool bRestore) { // 0x3DF03C
    for (int32 region = 0; region < 64; region++)
        SwitchRoadsOffInAreaForOneRegion(minX, maxX, minY, maxY, minZ,
                                         maxZ, bOff, bCars, region,
                                         bRestore);
    for (int32 i = 0; i < NumNodeSwitches; i++) {
        const CNodesSwitchedOnOrOff& sw = NodeSwitches[i];
        if (sw.MinX >= minX && sw.MinY >= minY && sw.MinZ >= minZ &&
            sw.MaxX <= maxX && sw.MaxY <= maxY && sw.MaxZ <= maxZ) {
            for (int32 j = i; j + 1 < NumNodeSwitches; j++)
                NodeSwitches[j] = NodeSwitches[j + 1];
            NumNodeSwitches--;
            i--;
        }
    }
    if (NumNodeSwitches <= 63 && !bRestore) {
        CNodesSwitchedOnOrOff& sw = NodeSwitches[NumNodeSwitches++];
        sw.MinX = minX;
        sw.MaxX = maxX;
        sw.MinY = minY;
        sw.MaxY = maxY;
        sw.MinZ = minZ;
        sw.MaxZ = maxZ;
        sw.bOff = bOff;
        sw.bCars = bCars;
    }
}

void CPathFind::TidyUpNodeSwitchesAfterMission() { // 0x3DF274
    if (NumNodeSwitches > 54)
        NumNodeSwitches = 54;
}

void CPathFind::SwitchPedRoadsOffInArea(float minX, float maxX,
                                        float minY, float maxY,
                                        float minZ, float maxZ, bool bOff,
                                        bool bRestore) { // 0x3DF290
    SwitchRoadsOffInArea(minX, maxX, minY, maxY, minZ, maxZ, bOff, false,
                         bRestore);
}

bool CPathFind::ThisNodeHasToBeSwitchedOff(CPathNode* node) { // 0x3DF2A0
    return node->SpecialFunction != 1 && node->SpecialFunction != 2;
}

int32 CPathFind::CountNeighboursToBeSwitchedOff(CPathNode* node) { // 0x3DF498
    int32 count = 0;
    int32 region = node->Address.Region;
    for (int32 i = 0; i < node->NumberAdjNodes; i++) {
        CNodeAddress adjAddr =
            pAdjacentNodes[region][node->IndexAdjacentNodes + i];
        if (!pNodes[adjAddr.Region])
            continue;
        if (ThisNodeHasToBeSwitchedOff(NodePtr(*this, adjAddr)))
            count++;
    }
    return count;
}

void CPathFind::SwitchOffNodeAndNeighbours(CPathNode* node,
                                           CPathNode** listA,
                                           CPathNode** listB, bool bOff,
                                           bool bRestore) { // 0x3DF2BC
    node->SwitchedOff = bRestore ? node->SwitchedOffOriginal : bOff;
    *listA = nullptr;
    if (listB)
        *listB = nullptr;
    if (CountNeighboursToBeSwitchedOff(node) > 2)
        return;
    int32 region = node->Address.Region;
    for (int32 i = 0; i < node->NumberAdjNodes; i++) {
        CNodeAddress adjAddr =
            pAdjacentNodes[region][node->IndexAdjacentNodes + i];
        if (!pNodes[adjAddr.Region])
            continue;
        CPathNode* adj = NodePtr(*this, adjAddr);
        if (!ThisNodeHasToBeSwitchedOff(adj))
            continue;
        if (bRestore) {
            if (adj->SwitchedOff == adj->SwitchedOffOriginal)
                continue;
        } else if (adj->SwitchedOff == bOff) {
            continue;
        }
        if (CountNeighboursToBeSwitchedOff(adj) > 2)
            continue;
        // Second candidate overwrites listB (original quirk; listB
        // must be non-null then or the original dereferences null).
        if (*listA == nullptr)
            *listA = adj;
        else
            *listB = adj;
    }
}

void CPathFind::SwitchRoadsInAngledArea(float, float, float, float,
                                        float, float, float, uint8,
                                        uint8) {} // 0x3DF494 empty

void CPathFind::MarkRoadNodeAsDontWander(float x, float y,
                                         float z) { // 0x3DF514
    CNodeAddress addr = FindNodeClosestToCoors(
        CVector(x, y, z), 0, kInf, false, false, false, false, false);
    if (addr.Region != 0xFFFF)
        NodePtr(*this, addr)->DontWanderHere = 1;
}

void CPathFind::UnMarkAllRoadNodesAsDontWander() { // 0x3DF588
    for (int32 region = 0; region < 64; region++) {
        if (!pNodes[region])
            continue;
        for (int32 i = 0; i < NumNodesCarNodes[region]; i++)
            pNodes[region][i].DontWanderHere = 0;
    }
}

void CPathFind::MarkRoadsBetweenLevelsInArea(float, float, float, float,
                                             float, float) {} // empty
void CPathFind::PedMarkRoadsBetweenLevelsInArea(float, float, float,
                                                float, float,
                                                float) {} // empty
void CPathFind::MarkRoadsBetweenLevelsNodeAndNeighbours(int32) {} // empty

namespace {
int32 AdjIndexOf(CPathFind& pf, CNodeAddress from, CNodeAddress to) {
    if (!pf.pNodes[from.Region] || !pf.pNodes[to.Region])
        return -1;
    CPathNode* node = &pf.pNodes[from.Region][from.Index];
    for (int32 i = 0; i < node->NumberAdjNodes; i++) {
        int32 idx = node->IndexAdjacentNodes + i;
        if (pf.pAdjacentNodes[from.Region][idx] == to)
            return idx;
    }
    return -1;
}
} // namespace

bool CPathFind::TestForPedTrafficLight(CNodeAddress from,
                                       CNodeAddress to) { // 0x3DF61C
    int32 idx = AdjIndexOf(*this, from, to);
    if (idx < 0)
        return false;
    return (pAdjacentNodesFlags[from.Region][idx] >> 1) & 1;
}

bool CPathFind::TestCrossesRoad(CNodeAddress from,
                                CNodeAddress to) { // 0x3DF8A0
    int32 idx = AdjIndexOf(*this, from, to);
    if (idx < 0)
        return false;
    return pAdjacentNodesFlags[from.Region][idx] & 1;
}

void CPathFind::FindStartPointOfRegion(int32 regionX, int32 regionY,
                                       float& x, float& y) { // 0x3DF948
    x = regionX * 750.0f - 3000.0f;
    y = regionY * 750.0f - 3000.0f;
}

void CPathFind::SetLinksBridgeLights(float minX, float maxX, float minY,
                                     float maxY, bool bOn) { // 0x3DF974
    for (int32 region = 0; region < 64; region++) {
        if (!pNodes[region])
            continue;
        for (int32 i = 0; i < NumCarPathLinks[region]; i++) {
            CCarPathLink& link = pLinks[region][i];
            float x = link.CoorsX * 0.125f;
            float y = link.CoorsY * 0.125f;
            if (x > minX && x < maxX && y > minY && y < maxY)
                link.BridgeLights = bOn;
        }
    }
}

CVector CPathFind::FindNodeCoorsForScript(CNodeAddress addr,
                                          bool* pFound) { // 0x3DFA3C
    if (addr.Region == 0xFFFF || !pNodes[addr.Region]) {
        if (pFound)
            *pFound = false;
        return CVector(0.0f, 0.0f, 0.0f);
    }
    if (pFound)
        *pFound = true;
    CPathNode* node = NodePtr(*this, addr);
    CVector coors(NodeX(*node), NodeY(*node), NodeZ(*node));
    if (node->Width == 0 || node->NumberAdjNodes == 0)
        return coors;
    // Adj index read via ThePaths node (quirk), list via this.
    int32 adjIdx =
        ThePaths.pNodes[addr.Region][addr.Index].IndexAdjacentNodes;
    CNodeAddress adjAddr = pAdjacentNodes[addr.Region][adjIdx];
    if (!pNodes[adjAddr.Region])
        return coors;
    CPathNode* adj = NodePtr(*this, adjAddr);
    float dx = NodeX(*adj) - coors.x;
    float dy = NodeY(*adj) - coors.y;
    float lenSq = dx * dx + dy * dy;
    if (lenSq > 0.0f) {
        float inv = 1.0f / std::sqrt(lenSq);
        dx *= inv;
        dy *= inv;
        if (dx < 0.0f) {
            dx = -dx;
            dy = -dy;
        }
    } else {
        dx = 1.0f; // dy left unnormalised in original
    }
    float offset = node->Width * 0.0625f + 2.7f;
    return CVector(coors.x - dy * offset, coors.y + dx * offset,
                   coors.z);
}

CVector CPathFind::FindNodeCoorsForScript(CNodeAddress from,
                                          CNodeAddress to, float* pAngle,
                                          bool* pFound) { // 0x3DFC10
    if (from.Region == 0xFFFF || to.Region == 0xFFFF ||
        !pNodes[from.Region] || !pNodes[to.Region]) {
        if (pFound)
            *pFound = false;
        return CVector(0.0f, 0.0f, 0.0f);
    }
    if (pFound)
        *pFound = true;
    CPathNode* fromNode = NodePtr(*this, from);
    CPathNode* toNode = NodePtr(*this, to);
    CVector fromCoors(NodeX(*fromNode), NodeY(*fromNode),
                      NodeZ(*fromNode));
    *pAngle = std::atan2(fromCoors.x - NodeX(*toNode),
                         NodeY(*toNode) - fromCoors.y) *
              180.0f / 3.1415927410125732f;
    if (fromNode->Width == 0)
        return fromCoors;
    CVector dir(NodeX(*toNode) - fromCoors.x,
                NodeY(*toNode) - fromCoors.y, 0.0f);
    dir.Normalise(); // original z is uninitialised stack (deviation)
    float offset = fromNode->Width * 0.0625f + 2.7f;
    return CVector(fromCoors.x + dir.y * offset,
                   fromCoors.y - dir.x * offset, fromCoors.z);
}

void CPathFind::Shutdown() { // 0x3DFE20
    for (int32 region = 0; region < 64; region++)
        if (pNodes[region])
            ext_RemoveModel(kDatBase + region);
}

CVector CPathFind::TakeWidthIntoAccountForWandering(
    CNodeAddress addr, uint16 packed) { // 0x3DFF14
    if (addr.Region == 0xFFFF || !pNodes[addr.Region])
        return CVector(0.0f, 0.0f, 0.0f);
    CPathNode* node = NodePtr(*this, addr);
    float ox = ((packed & 0xF) - 7) * node->Width * 0.00775f;
    float oy = (((packed >> 4) & 0xF) - 7) * node->Width * 0.00775f;
    return CVector(NodeX(*node) + ox, NodeY(*node) + oy, NodeZ(*node));
}

void CPathFind::TakeWidthIntoAccountForCoors(CNodeAddress from,
                                             CNodeAddress to,
                                             uint16 packed, float* pX,
                                             float* pY) { // 0x3DFFC0
    if (from.Region == 0xFFFF || to.Region == 0xFFFF ||
        !pNodes[from.Region] || !pNodes[to.Region])
        return;
    uint8 wFrom = NodePtr(*this, from)->Width;
    uint8 wTo = NodePtr(*this, to)->Width;
    uint8 width = wFrom < wTo ? wFrom : wTo;
    *pX += ((packed & 0xF) - 7) * width * 0.00775f;
    *pY += (((packed >> 4) & 0xF) - 7) * width * 0.00775f;
}

float CCarPathLink::OneWayLaneOffset() { // 0x3E0074
    if (LanesTo != 0 && LanesFro != 0)
        return Width / 86.4f + 0.5f;
    if (LanesTo == 0)
        return 0.5f - LanesFro * 0.5f;
    return 0.5f - LanesTo * 0.5f;
}

void CPathFind::MarkRegionsForCoors(CVector coors, float radius) { // 0x3E00C4
    MarkCircle(ToBeStreamed, coors.x, coors.y, radius);
}

void CPathFind::SetPathsNeededAtPosition(const CVector& coors) { // 0x3E01E0
    gPathPosn = coors;
    bPathsNeeded = true;
}

void CPathFind::UpdateStreaming(bool bForce) { // 0x3E0208
    if (!bForce && !bPathsNeeded &&
        ((ext_TimerMs ^ ext_TimerPrevMs) < 0x200u))
        return;
    std::memset(ToBeStreamed, 0, sizeof(ToBeStreamed));
    std::memset(ToBeStreamedForScript, 0, sizeof(ToBeStreamedForScript));
    if (ext_FindPlayerPed(-1)) {
        CVector pos = ext_FindPlayerCoors(-1);
        MarkCircle(ToBeStreamed, pos.x, pos.y, 350.0f);
    }
    if (bPathsNeeded) {
        MarkCircle(ToBeStreamed, gPathPosn.x, gPathPosn.y, 300.0f);
        bPathsNeeded = false;
    }
    // Vehicle pool walk (offsets TERAMATI; field names INFERENSI).
    if (ext_VehiclePool) {
        uint8* pool = static_cast<uint8*>(ext_VehiclePool);
        uint8* objects;
        uint8* flags;
        int32 size;
        std::memcpy(&objects, pool, 8);
        std::memcpy(&flags, pool + 8, 8);
        std::memcpy(&size, pool + 0x10, 4);
        for (int32 i = size - 1; i >= 0; i--) {
            if (static_cast<int8>(flags[i]) < 0)
                continue;
            uint8* veh = objects + static_cast<std::size_t>(i) * 0xC68;
            if (!veh)
                continue;
            int32 type;
            std::memcpy(&type, veh + 0x738, 4);
            if (type >= 0 && type <= 8 && ((1 << type) & 0x178))
                continue;
            if (veh[0x610] != 2)
                continue;
            uint8* matrix;
            std::memcpy(&matrix, veh + 0x18, 8);
            const uint8* coorsPtr = matrix ? matrix + 0x30 : veh + 8;
            float x, y;
            std::memcpy(&x, coorsPtr, 4);
            std::memcpy(&y, coorsPtr + 4, 4);
            MarkCircle(ToBeStreamed, x, y, 300.0f);
        }
    }
    if (bActiveRequestForRegions) {
        int32 rx0 = ClampRegionCoord(RequestMinX);
        int32 rx1 = ClampRegionCoord(RequestMaxX);
        int32 ry0 = ClampRegionCoord(RequestMinY);
        int32 ry1 = ClampRegionCoord(RequestMaxY);
        MarkRect(ToBeStreamed, rx0, rx1, ry0, ry1);
        MarkRect(ToBeStreamedForScript, rx0, rx1, ry0, ry1);
    }
    for (int32 rx = 0; rx < 8; rx++) {
        for (int32 ry = 0; ry < 8; ry++) {
            int32 idx = rx * 8 + ry;
            int32 region = rx + ry * 8;
            int32 model = kDatBase + region;
            if (ToBeStreamed[idx]) {
                if (!pNodes[region])
                    ext_RequestModel(model,
                                     ToBeStreamedForScript[idx] ? 4 : 8);
            } else if (pNodes[region]) {
                ext_RemoveModel(model);
            }
        }
    }
}

void CPathFind::MakeRequestForNodesToBeLoaded(float minX, float maxX,
                                              float minY,
                                              float maxY) { // 0x3E0858
    bActiveRequestForRegions = true;
    RequestMinX = minX;
    RequestMaxX = maxX;
    RequestMinY = minY;
    RequestMaxY = maxY;
    UpdateStreaming(true);
}

bool CPathFind::HaveRequestedNodesBeenLoaded() { // 0x3E088C
    return AreaLoaded(*this, RequestMinX, RequestMaxX, RequestMinY,
                      RequestMaxY);
}

bool CPathFind::AreNodesLoadedForArea(float minX, float maxX, float minY,
                                      float maxY) { // 0x3E09AC
    return AreaLoaded(*this, minX, maxX, minY, maxY);
}

void CPathFind::LoadSceneForPathNodes(CVector coors) { // 0x3E0AAC
    std::memset(ToBeStreamed, 0, sizeof(ToBeStreamed));
    MarkCircle(ToBeStreamed, coors.x, coors.y, 350.0f);
    for (int32 rx = 0; rx < 8; rx++)
        for (int32 ry = 0; ry < 8; ry++)
            if (ToBeStreamed[rx * 8 + ry])
                ext_RequestModel(kDatBase + rx + ry * 8, 0);
}

bool CPathFind::IsWaterNodeNearby(CVector coors, float radius) { // 0x3E0CCC
    for (int32 region = 0; region < 64; region++) {
        if (!pNodes[region])
            continue;
        for (int32 i = 0; i < NumNodesCarNodes[region]; i++) {
            CPathNode* node = &pNodes[region][i];
            if (!node->WaterNode)
                continue;
            if (Dist2D(coors.x, coors.y, NodeX(*node), NodeY(*node)) <
                radius)
                return true;
        }
    }
    return false;
}

void CPathFind::StartNewInterior(uint32 interiorId) { // 0x3E0D68
    bInteriorBeingBuilt = true;
    InteriorIDBeingBuilt = interiorId;
    NumNodesGiven = 0;
    NumLinksToExteriorNodes = 0;
    int32 slot = 0;
    while (InteriorID[slot] != 0xFFFFFFFFu)
        slot++; // original scans unbounded (quirk)
    NewInteriorSlot = slot;
}

CNodeAddress CPathFind::AddNodeToNewInterior( // 0x3E0DC8
    float x, float y, float z, bool bDontWander, int8 a, int8 b, int8 c,
    int8 d, int8 e, int8 f) {
    int32 i = NumNodesGiven;
    DontWanderGiven[i] = bDontWander ? 1 : 0;
    XCoorGiven[i] = x;
    YCoorGiven[i] = y;
    ZCoorGiven[i] = z;
    ConnectsToGiven[i][0] = a;
    ConnectsToGiven[i][1] = b;
    ConnectsToGiven[i][2] = c;
    ConnectsToGiven[i][3] = d;
    ConnectsToGiven[i][4] = e;
    ConnectsToGiven[i][5] = f;
    NumNodesGiven = i + 1;
    return CNodeAddress(static_cast<uint16>(NewInteriorSlot + 64),
                        static_cast<uint16>(i));
}

void CPathFind::AddInteriorLink(int32 from, int32 to) { // 0x3E0E54
    auto addOne = [](int32 node, int32 other) {
        int32 slot = 0;
        while (slot <= 5 && ConnectsToGiven[node][slot] >= 0)
            slot++;
        ConnectsToGiven[node][slot] = static_cast<int8>(other);
    };
    addOne(from, to);
    addOne(to, from);
}

void CPathFind::AddInteriorLinkToExternalNode(int32 node,
                                              CNodeAddress addr) { // 0x3E0ED0
    aInteriorNodeLinkedToExterior[NumLinksToExteriorNodes] = node;
    aExteriorNodeLinkedTo[NumLinksToExteriorNodes] = addr;
    NumLinksToExteriorNodes++;
}

void CPathFind::RemoveInteriorLinks(int32 node) { // 0x3E0F04
    for (int32 i = 0; i < NumNodesGiven; i++) {
        if (i == node) {
            for (int32 j = 0; j < 6; j++)
                ConnectsToGiven[i][j] = -1;
        } else {
            for (int32 j = 0; j < 6; j++)
                if (ConnectsToGiven[i][j] == node)
                    ConnectsToGiven[i][j] = -1;
        }
    }
}

CNodeAddress CPathFind::FindNearestExteriorNodeToInteriorNode(
    int32 node) { // 0x3E0FCC
    CVector coors(XCoorGiven[node], YCoorGiven[node], ZCoorGiven[node]);
    // Uses ThePaths global (original).
    return ThePaths.FindNodeClosestToCoors(coors, 1, 3.0f, false, false,
                                           false, true, false);
}

void MakeSureLinkExists(int8 from, int8 to) { // 0x3E1030
    for (int32 i = 0; i < 6; i++)
        if (ConnectsToGiven[to][i] == from)
            return;
    for (int32 i = 0; i < 6; i++)
        if (ConnectsToGiven[to][i] < 0) {
            ConnectsToGiven[to][i] = from;
            return;
        }
}

void SetOneAdjacentNodeForThisNode(int32 nodeRegion, int8 slot,
                                   int32 adjRegion, int32 adjIndex,
                                   int32 interiorSlot,
                                   int32& count) { // 0x3E1110
    int32 region = 64 + interiorSlot;
    ThePaths.pAdjacentNodes[region][count] =
        CNodeAddress(static_cast<uint16>(adjRegion),
                     static_cast<uint16>(adjIndex));
    CPathNode* a = &ThePaths.pNodes[nodeRegion][slot];
    CPathNode* b = &ThePaths.pNodes[adjRegion][adjIndex];
    float dx = NodeX(*a) - NodeX(*b);
    float dy = NodeY(*a) - NodeY(*b);
    float dz = NodeZ(*a) - NodeZ(*b);
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    int32 d = static_cast<int32>(dist);
    if (dist > 255.0f)
        d = 255;
    else if (d == 0)
        d = 1;
    ThePaths.pAdjacentNodesDist[region][count] = static_cast<uint8>(d);
    ThePaths.pAdjacentNodesFlags[region][count] = 0;
    a->NumberAdjNodes = static_cast<uint8>(a->NumberAdjNodes + 1);
    count++;
}

void CPathFind::CompleteNewInterior(CNodeAddress* pAddr) { // 0x3E124C
    if (pAddr)
        pAddr->Region = 0xFFFF; // never filled further (quirk)
    if (NumNodesGiven != 0) {
        int32 slot = NewInteriorSlot;
        int32 region = 64 + slot;
        uint8 group;
        if (NumLinksToExteriorNodes >= 1) {
            CNodeAddress ext = aExteriorNodeLinkedTo[0];
            group = pNodes[ext.Region][ext.Index].Group;
        } else {
            group = static_cast<uint8>(slot + 100);
        }
        InteriorID[slot] = InteriorIDBeingBuilt;
        pNodes[region] = static_cast<CPathNode*>(ext_Malloc(
            static_cast<std::size_t>(NumNodesGiven) * 0x28));
        for (int32 i = 0; i < NumNodesGiven; i++) {
            CPathNode& node = pNodes[region][i];
            std::memset(&node, 0, sizeof(node));
            node.CoorsX = static_cast<int16>(XCoorGiven[i] * 8.0f);
            node.CoorsY = static_cast<int16>(YCoorGiven[i] * 8.0f);
            node.CoorsZ = static_cast<int16>(ZCoorGiven[i] * 8.0f);
            node.Address = CNodeAddress(static_cast<uint16>(region),
                                        static_cast<uint16>(i));
            node.Width = 0;
            node.Group = group;
            node.OnDeadEnd = 0;
            node.SwitchedOff = 1;
            node.SwitchedOffOriginal = 1;
            node.RoadBlock = 0;
            node.WaterNode = 0;
            node.AlreadyFound = 0;
            node.DontWanderHere = DontWanderGiven[i] ? 1 : 0;
            node.InteriorNode = 1;
            node.Speed = 0;
            node.Density = 15;
            node.SpecialFunction = 0;
            node.DistanceToTarget = 0x7FFE;
        }
        for (int32 i = 0; i < NumNodesGiven; i++)
            for (int32 j = 0; j < 6; j++)
                if (ConnectsToGiven[i][j] >= 0)
                    MakeSureLinkExists(static_cast<int8>(i),
                                       ConnectsToGiven[i][j]);
        int32 totalAdj = 0;
        for (int32 i = 0; i < NumNodesGiven; i++)
            for (int32 j = 0; j < 6; j++)
                if (ConnectsToGiven[i][j] >= 0)
                    totalAdj++;
        pAdjacentNodes[region] = static_cast<CNodeAddress*>(
            ext_Malloc(static_cast<std::size_t>(totalAdj + 0xC0) * 4));
        pAdjacentNodesDist[region] = static_cast<uint8*>(
            ext_Malloc(static_cast<std::size_t>(totalAdj + 0xC0)));
        pAdjacentNodesFlags[region] = static_cast<uint8*>(
            ext_Malloc(static_cast<std::size_t>(totalAdj + 0xC0)));
        int32 count = 0;
        for (int32 i = 0; i < NumNodesGiven; i++) {
            pNodes[region][i].IndexAdjacentNodes =
                static_cast<int16>(count);
            pNodes[region][i].NumberAdjNodes = 0;
            for (int32 j = 0; j < 6; j++) {
                int8 target = ConnectsToGiven[i][j];
                if (target < 0)
                    continue;
                SetOneAdjacentNodeForThisNode(region,
                                              static_cast<int8>(i),
                                              region, target, slot,
                                              count);
            }
        }
        for (int32 i = 0; i < 0xC0; i++)
            pAdjacentNodes[region][totalAdj + i].Region = 0xFFFF;
        NumNodes[region] = NumNodesGiven;
        NumNodesCarNodes[region] = 0;
        NumNodesPedNodes[region] = NumNodesGiven;
        NumCarPathLinks[region] = 0;
        NumAdjNodesOnList[region] = totalAdj;
        for (int32 i = 0; i < NumLinksToExteriorNodes; i++) {
            CNodeAddress interior(
                static_cast<uint16>(region),
                static_cast<uint16>(aInteriorNodeLinkedToExterior[i]));
            AddDynamicLinkBetween2Nodes_For1Node(
                interior, aExteriorNodeLinkedTo[i]);
            AddDynamicLinkBetween2Nodes_For1Node(
                aExteriorNodeLinkedTo[i], interior);
        }
    }
    bInteriorBeingBuilt = false;
}

void CPathFind::AddDynamicLinkBetween2Nodes(CNodeAddress a,
                                            CNodeAddress b) { // 0x3E1910
    AddDynamicLinkBetween2Nodes_For1Node(a, b);
    AddDynamicLinkBetween2Nodes_For1Node(b, a);
}

void CPathFind::AddDynamicLinkBetween2Nodes_For1Node(
    CNodeAddress a, CNodeAddress b) { // 0x3E1954
    CPathNode* node = NodePtr(*this, a);
    int32 oldIndex = node->IndexAdjacentNodes;
    int32 newIndex = oldIndex;
    if (NumAdjNodesOnList[a.Region] > oldIndex) {
        int32 scan = NumAdjNodesOnList[a.Region];
        while (pAdjacentNodes[a.Region][scan].Region != 0xFFFF)
            scan += 12;
        newIndex = scan;
        for (int32 i = 0; i < node->NumberAdjNodes; i++) {
            pAdjacentNodes[a.Region][newIndex + i] =
                pAdjacentNodes[a.Region][oldIndex + i];
            pAdjacentNodesDist[a.Region][newIndex + i] =
                pAdjacentNodesDist[a.Region][oldIndex + i];
            pAdjacentNodesFlags[a.Region][newIndex + i] =
                pAdjacentNodesFlags[a.Region][oldIndex + i];
        }
        if (a.Region <= 63) {
            for (int32 k = 0; k < 16; k++) {
                if (OldAdjNodeIndex[a.Region][k] < 0) {
                    OldAdjNodeIndex[a.Region][k] = oldIndex;
                    NewAdjNodeIndex[a.Region][k] = newIndex;
                    break;
                }
            }
        }
    }
    int32 idx = newIndex + node->NumberAdjNodes;
    pAdjacentNodes[a.Region][idx] = b;
    pAdjacentNodesDist[a.Region][idx] = 5;
    pAdjacentNodesFlags[a.Region][idx] = 0;
    node->NumberAdjNodes = static_cast<uint8>(node->NumberAdjNodes + 1);
    node->IndexAdjacentNodes = static_cast<int16>(newIndex);
}

void CPathFind::RemoveInterior(uint32 interiorId) { // 0x3E1CAC
    for (int32 slot = 0; slot < 8; slot++) {
        if (InteriorID[slot] != interiorId)
            continue;
        int32 interiorRegion = 64 + slot;
        InteriorID[slot] = 0xFFFFFFFFu;
        for (int32 region = 0; region < 64; region++) {
            if (!pNodes[region])
                continue;
            for (int32 i = NumNodesCarNodes[region];
                 i < NumNodes[region]; i++) {
                CPathNode* node = &pNodes[region][i];
                if (NumAdjNodesOnList[region] >
                    node->IndexAdjacentNodes) {
                    bool removed = false;
                    bool hasInterior = false;
                    for (int32 j = 0; j < node->NumberAdjNodes; j++) {
                        int32 idx = node->IndexAdjacentNodes + j;
                        CNodeAddress adjAddr =
                            pAdjacentNodes[region][idx];
                        if (adjAddr.Region == interiorRegion) {
                            // Shift remaining adj entries left over
                            // the removed one in the pointer arrays
                            // is done via base-pointer bump in the
                            // original for later entries; here we
                            // compact entries (deviation noted:
                            // original bumps pAdjacentNodes base).
                            for (int32 k = j;
                                 k + 1 < node->NumberAdjNodes; k++) {
                                int32 dst = node->IndexAdjacentNodes + k;
                                pAdjacentNodes[region][dst] =
                                    pAdjacentNodes[region][dst + 1];
                                pAdjacentNodesDist[region][dst] =
                                    pAdjacentNodesDist[region][dst + 1];
                                pAdjacentNodesFlags[region][dst] =
                                    pAdjacentNodesFlags[region][dst + 1];
                            }
                            node->NumberAdjNodes = static_cast<uint8>(
                                node->NumberAdjNodes - 1);
                            j--;
                            removed = true;
                        } else if (adjAddr.Region > 63) {
                            hasInterior = true;
                        }
                    }
                    if (!removed && !hasInterior) {
                        for (int32 k = 0; k < 12; k++)
                            pAdjacentNodes[region]
                                          [node->IndexAdjacentNodes + k]
                                              .Region = 0xFFFF;
                        for (int32 k = 0; k < 16; k++) {
                            if (NewAdjNodeIndex[region][k] ==
                                node->IndexAdjacentNodes) {
                                node->IndexAdjacentNodes =
                                    static_cast<int16>(
                                        OldAdjNodeIndex[region][k]);
                                OldAdjNodeIndex[region][k] = -1;
                                NewAdjNodeIndex[region][k] = -1;
                                break;
                            }
                        }
                    }
                }
            }
        }
        ext_Free(pNodes[interiorRegion]);
        pNodes[interiorRegion] = nullptr;
        ext_Free(pAdjacentNodes[interiorRegion]);
        pAdjacentNodes[interiorRegion] = nullptr;
        ext_Free(pAdjacentNodesDist[interiorRegion]);
        pAdjacentNodesDist[interiorRegion] = nullptr;
        ext_Free(pAdjacentNodesFlags[interiorRegion]);
        pAdjacentNodesFlags[interiorRegion] = nullptr;
        NumNodes[interiorRegion] = 0;
        NumNodesCarNodes[interiorRegion] = 0;
        NumNodesPedNodes[interiorRegion] = 0;
        NumCarPathLinks[interiorRegion] = 0;
        NumAdjNodesOnList[interiorRegion] = 0;
    }
}

CNodeAddress CPathFind::ReturnInteriorNodeIndex(uint32 interiorId,
                                                int32 index) { // 0x3E21EC
    for (int32 slot = 0; slot < 8; slot++)
        if (InteriorID[slot] == interiorId)
            return CNodeAddress(static_cast<uint16>(64 + slot),
                                static_cast<uint16>(index));
    return CNodeAddress(0xFFFF, 0);
}

CLinkAddress CPathFind::FindLinkBetweenNodes(CNodeAddress a,
                                             CNodeAddress b) { // 0x3E22C4
    if (!pNodes[a.Region] || !pNodes[b.Region])
        return CLinkAddress(0xFFFF);
    // Node/adj/link arrays via ThePaths (quirk); unbounded scan in
    // original if b is not adjacent.
    CPathNode* node = &ThePaths.pNodes[a.Region][a.Index];
    int32 idx = node->IndexAdjacentNodes;
    while (ThePaths.pAdjacentNodes[a.Region][idx] != b)
        idx++;
    return ThePaths.pAdjacentLinks[a.Region][idx];
}

CVector CPathFind::FindParkingNodeInArea(float minX, float maxX,
                                         float minY, float maxY,
                                         float minZ, float maxZ) { // 0x3E2360
    CVector first(0.0f, 0.0f, 0.0f), chosen(0.0f, 0.0f, 0.0f);
    bool haveFirst = false, haveChosen = false;
    int32 count = 0;
    for (int32 region = 0; region < 64; region++) {
        if (!pNodes[region])
            continue;
        for (int32 i = 0; i < NumNodesCarNodes[region]; i++) {
            CPathNode* node = &pNodes[region][i];
            float x = NodeX(*node), y = NodeY(*node), z = NodeZ(*node);
            if (x <= minX || x >= maxX || y <= minY || y >= maxY ||
                z <= minZ || z >= maxZ)
                continue;
            if (node->SpecialFunction != 2)
                continue;
            if (count == 0) {
                first = CVector(x, y, z);
                haveFirst = true;
            }
            if (count == ParkingNodeCounter) {
                chosen = CVector(x, y, z);
                haveChosen = true;
            }
            count++;
        }
    }
    ParkingNodeCounter =
        (ParkingNodeCounter + 1 >= count) ? 0 : ParkingNodeCounter + 1;
    if (!haveFirst)
        return CVector(0.0f, 0.0f, 0.0f);
    return haveChosen ? chosen : first;
}

bool CPathFind::Save() { // 0x57F1F8
    int32* buf = static_cast<int32*>(std::malloc(4));
    *buf = NumNodeSwitches;
    ext_SaveData(buf, 4);
    std::free(buf);
    for (int32 i = 0; i < NumNodeSwitches; i++) {
        void* entry = std::malloc(0x1C);
        std::memcpy(entry, &NodeSwitches[i], 0x1C);
        ext_SaveData(entry, 0x1C);
        std::free(entry);
    }
    return true;
}

bool CPathFind::Load() { // 0x57F2A0
    ext_LoadData(&NumNodeSwitches, 4);
    for (int32 i = 0; i < NumNodeSwitches; i++)
        ext_LoadData(&NodeSwitches[i], 0x1C);
    return true;
}
