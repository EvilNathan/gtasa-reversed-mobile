#pragma once

#include "../../core/Types.h"
#include "Vector.h" // CVector

// CPathFind + CPathNode/CCarPathLink/CNodeAddress/CLinkAddress/
// CNodesSwitchedOnOrOff/CNodeRoute — original in
// Control/pathfind.cpp/.h (DWARF decl pathfind.h:67/105/145/263/
// 343/387, Route.h:361). All 88 ledger CPathFind symbols plus
// CCarPathLink::OneWayLaneOffset and the pathfind.cpp free helpers
// (BitfieldError, SwapEndianness<CPathNode>, MakeSureLinkExists,
// SetOneAdjacentNodeForThisNode) are reimplemented in PathFind.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11), 0x3DB3D4..0x3E23A0 and
// Save/Load at 0x57F1F8/0x57F2A0. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout notes (TERAMATI, DWARF + disassembly):
// - 72 node regions: 64 exterior (8x8 grid of 750-unit cells over
//   [-3000,3000]^2) + 8 interior slots (regions 64..71).
// - CPathNode is 0x28 in memory but 0x1C in nodes*.dat (the two
//   list pointers are stored as 32-bit words in the file).
// - Bitfields are declared LSB-first in DWARF order; e.g. byte
//   0x21 bit0 is SwitchedOffOriginal (LoadPathFindData copies
//   SwitchedOff into it), Density is the low nibble of 0x22 and
//   SpecialFunction the high nibble, LanesTo is bits 0..2 of
//   CCarPathLink+0x0B and LanesFro bits 3..5.
// - ColourGroups is UInt8[2] (car/ped flood-fill colour counts),
//   padded to 8 before apHashTable[512].
// - ThePaths (0x9869C0, 0x4CA8 bytes) and EmptyNodeAddress
//   (0x98B688) are defined in PathFind.cpp. Other TUs currently
//   reach ThePaths by raw offset / asm label (Streaming.cpp,
//   FileLoader.cpp, World.cpp, Interior.cpp, Object.cpp,
//   Vehicles/CarCtrl.cpp carries its own local copy of these
//   layouts with the 0x21/0x22 bit order flipped — dedupe at
//   integration; Interior.h and Vehicles/CarCtrl.h also define
//   their own CNodeAddress, so do not include them with this
//   header in one TU).

struct RwStream;
class CMatrix;
class CTempPathNode;      // only forward-declared in DWARF
class CTempNode;          // ditto (PreparePathDataForType)
class CPathInfoForObject; // ditto

// pathfind.h:105, size 0x4. All methods inline in the original
// (no symbols in the binary); semantics TERAMATI from call sites.
class CNodeAddress {
public:
    uint16 Region; // 0x00
    uint16 Index;  // 0x02

    CNodeAddress() = default;
    CNodeAddress(uint16 region, uint16 index)
        : Region(region), Index(index) {}

    uint32 GetRegion() const { return Region; }
    uint32 GetIndex() const { return Index; }
    void Set(uint32 region, uint32 index) {
        Region = static_cast<uint16>(region);
        Index = static_cast<uint16>(index);
    }
    void SetEmpty() { Region = 0xFFFF; Index = 0xFFFF; }
    bool IsEmpty() const { return Region == 0xFFFF; }
    bool IsInterior() { return Region >= 64; }
    bool operator==(const CNodeAddress& o) const {
        return Region == o.Region && Index == o.Index;
    }
    bool operator!=(const CNodeAddress& o) const { return !(*this == o); }
    bool operator<(const CNodeAddress& o) const {
        return Region < o.Region ||
               (Region == o.Region && Index < o.Index);
    }
    bool operator<=(const CNodeAddress& o) const { return !(o < *this); }
    bool operator>(const CNodeAddress& o) const { return o < *this; }
    bool operator>=(const CNodeAddress& o) const { return !(*this < o); }
};
VALIDATE_SIZE(CNodeAddress, 0x4);
VALIDATE_OFFSET(CNodeAddress, Region, 0x0);
VALIDATE_OFFSET(CNodeAddress, Index, 0x2);

// pathfind.h:145, size 0x2. Address packs region<<10 | index
// (TERAMATI: FindLinkBetweenNodes / GetLink call sites).
class CLinkAddress {
public:
    uint16 Address; // 0x00

    CLinkAddress() = default;
    explicit CLinkAddress(uint16 address) : Address(address) {}

    uint32 GetRegion() const { return Address >> 10; }
    uint32 GetIndex() const { return Address & 0x3FF; }
    void Set(uint32 region, uint32 index) {
        Address = static_cast<uint16>((region << 10) | index);
    }
    void SetEmpty() { Address = 0xFFFF; }
    bool IsEmpty() const { return Address == 0xFFFF; }
    bool operator==(const CLinkAddress& o) const {
        return Address == o.Address;
    }
    bool operator!=(const CLinkAddress& o) const { return !(*this == o); }
};
VALIDATE_SIZE(CLinkAddress, 0x2);
VALIDATE_OFFSET(CLinkAddress, Address, 0x0);

// pathfind.h:67, size 0x1C. One recorded road switch area.
struct CNodesSwitchedOnOrOff {
    float MinX;  // 0x00
    float MaxX;  // 0x04
    float MinY;  // 0x08
    float MaxY;  // 0x0C
    float MinZ;  // 0x10
    float MaxZ;  // 0x14
    bool bOff;   // 0x18
    bool bCars;  // 0x19
    uint8 m_pad[2];
};
VALIDATE_SIZE(CNodesSwitchedOnOrOff, 0x1C);
VALIDATE_OFFSET(CNodesSwitchedOnOrOff, bOff, 0x18);
VALIDATE_OFFSET(CNodesSwitchedOnOrOff, bCars, 0x19);

// pathfind.h:263, size 0x28. Coors are world units * 8.
class CPathNode {
public:
    CPathNode* pNext;          // 0x00
    CPathNode* pPrevious;      // 0x08
    int16 CoorsX;              // 0x10
    int16 CoorsY;              // 0x12
    int16 CoorsZ;              // 0x14
    int16 DistanceToTarget;    // 0x16
    int16 IndexAdjacentNodes;  // 0x18
    CNodeAddress Address;      // 0x1A
    uint8 Width;               // 0x1E
    uint8 Group;               // 0x1F
    uint8 NumberAdjNodes : 4;  // 0x20 bits 0..3
    uint8 OnDeadEnd : 1;       //      bit 4
    uint8 SwitchedOff : 1;     //      bit 5
    uint8 RoadBlock : 1;       //      bit 6
    uint8 WaterNode : 1;       //      bit 7
    uint8 SwitchedOffOriginal : 1; // 0x21 bit 0
    uint8 AlreadyFound : 1;        //      bit 1
    uint8 DontWanderHere : 1;      //      bit 2
    uint8 InteriorNode : 1;        //      bit 3
    uint8 Speed : 2;               //      bits 4..5
    uint8 Dummy : 2;               //      bits 6..7
    uint8 Density : 4;             // 0x22 bits 0..3
    uint8 SpecialFunction : 4;     //      bits 4..7
    uint8 m_pad[5];                // 0x23

    CPathNode* GetPrevious() { return pPrevious; }
    CPathNode* GetNext() { return pNext; }
    void SetPrevious(CPathNode* p) { pPrevious = p; }
    void SetNext(CPathNode* p) { pNext = p; }
    void SetCoors(float x, float y, float z) {
        CoorsX = static_cast<int16>(x * 8.0f);
        CoorsY = static_cast<int16>(y * 8.0f);
        CoorsZ = static_cast<int16>(z * 8.0f);
    }
    void SetCoors(CVector coors) { SetCoors(coors.x, coors.y, coors.z); }
    CVector GetCoors() {
        return CVector(CoorsX * 0.125f, CoorsY * 0.125f,
                       CoorsZ * 0.125f);
    }
    void GetCoors(CVector& out) const {
        out = CVector(CoorsX * 0.125f, CoorsY * 0.125f,
                      CoorsZ * 0.125f);
    }
};
VALIDATE_SIZE(CPathNode, 0x28);
VALIDATE_OFFSET(CPathNode, CoorsX, 0x10);
VALIDATE_OFFSET(CPathNode, IndexAdjacentNodes, 0x18);
VALIDATE_OFFSET(CPathNode, Address, 0x1A);
VALIDATE_OFFSET(CPathNode, Width, 0x1E);
VALIDATE_OFFSET(CPathNode, Group, 0x1F);

// pathfind.h:343, size 0xE. Coors are world units * 8, DirXb/DirYb
// are the link direction * 100 (INFERENSI naming, TERAMATI use).
class CCarPathLink {
public:
    int16 CoorsX;        // 0x00
    int16 CoorsY;        // 0x02
    CNodeAddress Node1;  // 0x04
    int8 DirXb;          // 0x08
    int8 DirYb;          // 0x09
    uint8 Width;         // 0x0A
    uint8 LanesTo : 3;   // 0x0B bits 0..2
    uint8 LanesFro : 3;  //      bits 3..5
    uint8 TrafficLightsNode1HasMoreNeighbours : 1; // bit 6
    uint8 Dummy1 : 1;    //      bit 7
    uint8 TrafficLightsCycle : 2; // 0x0C bits 0..1
    uint8 BridgeLights : 1;       //      bit 2
    uint8 m_padBits : 5;
    uint8 m_pad;         // 0x0D

    float OneWayLaneOffset(); // 0x3E0074
    void SetCoorsX(float x) { CoorsX = static_cast<int16>(x * 8.0f); }
    void SetCoorsY(float y) { CoorsY = static_cast<int16>(y * 8.0f); }
    float GetCoorsX() { return CoorsX * 0.125f; }
    float GetCoorsY() { return CoorsY * 0.125f; }
    CVector GetCoors() {
        return CVector(CoorsX * 0.125f, CoorsY * 0.125f, 0.0f);
    }
};
VALIDATE_SIZE(CCarPathLink, 0xE);
VALIDATE_OFFSET(CCarPathLink, Node1, 0x4);
VALIDATE_OFFSET(CCarPathLink, DirXb, 0x8);
VALIDATE_OFFSET(CCarPathLink, Width, 0xA);

// Route.h:361, size 0x24. Methods inline in the original except
// pool operator new/delete (0x3EF6D8/0x3EF75C, Pools batch — not
// defined here). Inline bodies INFERENSI from ComputeRoute use.
class CNodeRoute {
public:
    int32 m_iRouteSize;              // 0x00
    CNodeAddress m_routePoints[8];   // 0x04

    void Clear() { m_iRouteSize = 0; }
    bool Add(const CNodeAddress& addr) {
        if (m_iRouteSize >= 8)
            return false;
        m_routePoints[m_iRouteSize++] = addr;
        return true;
    }
    const CNodeAddress& Get(int32 i) const { return m_routePoints[i]; }
    int32 GetSize() const { return m_iRouteSize; }
    void SetSize(int32 size) { m_iRouteSize = size; }
};
VALIDATE_SIZE(CNodeRoute, 0x24);
VALIDATE_OFFSET(CNodeRoute, m_routePoints, 0x4);

// pathfind.h:387, size 0x4CA8.
class CPathFind {
public:
    uint8 ColourGroups[2];                 // 0x0000
    uint8 m_pad0[6];
    CPathNode* apHashTable[512];           // 0x0008
    CPathNode* pNodes[72];                 // 0x1008
    CCarPathLink* pLinks[72];              // 0x1248
    CNodeAddress* pAdjacentNodes[72];      // 0x1488
    uint8* pAdjacentNodesDist[72];         // 0x16C8
    uint8* pAdjacentNodesFlags[72];        // 0x1908
    CLinkAddress* pAdjacentLinks[72];      // 0x1B48
    CTempPathNode* pTNodes[72];            // 0x1D88
    int32 NumNodes[72];                    // 0x1FC8
    int32 NumNodesCarNodes[72];            // 0x20E8
    int32 NumNodesPedNodes[72];            // 0x2208
    int32 NumCarPathLinks[72];             // 0x2328
    int32 NumAdjNodesOnList[72];           // 0x2448
    int32 OldAdjNodeIndex[64][16];         // 0x2568
    int32 NewAdjNodeIndex[64][16];         // 0x3568
    int32 NodesOnListDuringPathfinding;    // 0x4568
    uint32 InteriorID[8];                  // 0x456C
    int32 NumNodeSwitches;                 // 0x458C
    CNodesSwitchedOnOrOff NodeSwitches[64]; // 0x4590
    bool bActiveRequestForRegions;         // 0x4C90
    uint8 m_pad1[3];
    float RequestMinX;                     // 0x4C94
    float RequestMaxX;                     // 0x4C98
    float RequestMinY;                     // 0x4C9C
    float RequestMaxY;                     // 0x4CA0
    uint8 m_pad2[4];

    void Init();                    // 0x3DB3DC
    void ReInit();                  // 0x3DB450
    void Shutdown();                // 0x3DFE20
    void PreparePathData();         // 0x3DB470 (empty)
    void LoadPathFindData(int32 region);              // 0x3DB474
    void LoadPathFindData(RwStream* stream, int32 region); // 0x3DB4EC
    void UnLoadPathFindData(int32 region);            // 0x3DBA68
    void SavePathFindData();        // inline-only, no symbol
    void TryToMergeExternalNode(float, float, float, CPathInfoForObject*,
                                float, CTempNode*, int32, uint8);
    void PreparePathDataForType(uint8, CTempNode*, float,
                                CPathInfoForObject*, int32);
    void ComputeRoute(const uint8 type, const CVector& from,
                      const CVector& to, const CNodeAddress& fromNode,
                      CNodeRoute& route);          // 0x3DBB48
    void DoPathSearch(uint8 type, CVector from, CNodeAddress fromNode,
                      CVector to, CNodeAddress* outNodes,
                      int16* outCount, int32 maxNodes, float* outDist,
                      float maxDist, CNodeAddress* pTargetNode,
                      float targetDist, bool bAllowWater,
                      CNodeAddress startNode, bool bFromCar,
                      bool bUnk);                  // 0x3DBC30
    void RemoveBadStartNode(CVector coors, CNodeAddress* nodes,
                            int16* count);         // 0x3DC8A0
    void CountFloodFillGroups(uint8 type);         // 0x3DC970
    void CheckGrid();                              // 0x3DCB40
    float CalcDistToAnyConnectingLinks(CPathNode* node,
                                       CVector coors); // 0x3DDB48
    void FindNodeClosestInRegion(CNodeAddress* result, uint16 region,
                                 CVector coors, uint8 type,
                                 float* dist, bool bSwitchedOff,
                                 bool bWater, bool bInterior,
                                 bool bUnk);       // 0x3DDC88
    CNodeAddress FindNodeClosestToCoors(CVector coors, uint8 type,
                                        float maxDist, bool bSwitchedOff,
                                        bool bWater, bool bInterior,
                                        bool bUnk1, bool bUnk2); // 0x3DC270
    CNodeAddress FindNthNodeClosestToCoors(CVector coors, uint8 type,
                                           float maxDist, bool bSwitchedOff,
                                           bool bWater, int32 nth,
                                           bool bInterior, bool bUnk,
                                           CNodeAddress* pResult); // 0x3DDF14
    void Find2NodesForCarCreation(CVector coors, CNodeAddress* pFrom,
                                  CNodeAddress* pTo, bool bWater); // 0x3DE0FC
    void RecordNodesClosestToCoors(CVector coors, uint8 type, int32 num,
                                   CNodeAddress* results, float maxDist,
                                   bool bSwitchedOff, bool bWater,
                                   bool bInterior, bool bUnk); // 0x3DE598
    bool These2NodesAreAdjacent(CNodeAddress a, CNodeAddress b); // 0x3DE74C
    int32 RecordNodesInCircle(const CVector& coors, float radius,
                              uint8 type, int32 num,
                              CNodeAddress* results, bool bSwitchedOff,
                              bool bWater, bool bInterior, bool bUnk1,
                              bool bUnk2);         // 0x3DE7D4
    CNodeAddress FindNodeClosestToCoorsFavourDirection(
        CVector coors, uint8 type, float dirX, float dirY); // 0x3DE940
    void FindNodePairClosestToCoors(CVector coors, uint8 type,
                                    CNodeAddress* pFrom, CNodeAddress* pTo,
                                    float* pDist, float maxDist,
                                    float minDist, bool bSwitchedOff,
                                    bool bWater, bool bInterior); // 0x3DEAB0
    int32 FindNodeNearCoors(CVector, uint8, float, float); // inline-only
    float FindNodeOrientationForCarPlacement(CNodeAddress node); // 0x3DEDD4
    float FindNodeOrientationForCarPlacementFacingDestination(
        CNodeAddress node, float destX, float destY, bool bUnk); // 0x3DEF70 (returns 0)
    int16 FindHashValue(int32 value);              // inline-only
    void FindNextNodeWandering(uint8 type, CVector coors,
                               CNodeAddress* pFrom, CNodeAddress* pTo,
                               uint8 dir, uint8* pDirOut); // 0x3DCBA8
    uint8 GenerateCarCreationCoors(float, float, float, float, float,
                                   float, bool, CVector*, CNodeAddress*,
                                   CNodeAddress*, float*, bool);
    uint8 GeneratePedCreationCoors(float minX, float maxX, float minY,
                                   float maxY, float minZ, float maxZ,
                                   CVector* pCoors, CNodeAddress* pFrom,
                                   CNodeAddress* pTo, float* pDist,
                                   bool bInterior, CMatrix* pMatrix); // 0x3DCFCC
    bool GeneratePedCreationCoors_Interior(float x, float y,
                                           CVector* pCoors,
                                           CNodeAddress* pFrom,
                                           CNodeAddress* pTo,
                                           float* pDist); // 0x3DD5F0
    bool TestCoorsCloseness(CVector coors, uint8 type,
                            CVector target);       // 0x3DD91C
    float CalcRoadDensity(float x, float y);       // 0x3DD9BC
    void RemoveNodeFromList(CPathNode* node);      // 0x3DC874
    void AddNodeToList(CPathNode* node, int32 hash); // 0x3DC83C
    void AllocatePathFindInfoMem();                // 0x3DEF78 (empty)
    void StoreNodeInfoCar(int16, int16, int8, int8, int16, int16, int16,
                          float, int8, int8, bool, bool, uint8, bool,
                          bool, uint8, uint8);     // 0x3DEF7C (empty)
    void StoreNodeInfoPed(int16, int16, int8, int8, int16, int16, int16,
                          float, bool, uint8, bool, uint8); // 0x3DEF80 (empty)
    void StoreDetachedNodeInfoPed(int32, int8, int32, float, float,
                                  float, float, bool, bool, bool, uint8,
                                  bool, uint8, bool); // 0x3DEF84 (empty)
    void StoreDetachedNodeInfoCar(int32, int8, int32, float, float,
                                  float, float, int8, int8, bool, bool,
                                  uint8, bool, bool, uint8, bool,
                                  uint8);          // 0x3DEF88 (empty)
    void ArrangeOneNodeList(CPathInfoForObject*, int16); // inline-only
    void RegisterMarker(CVector* coors);           // 0x3DEF8C (empty)
    bool ThisNodeWillLeadIntoADeadEnd(CPathNode* node,
                                      CPathNode* from); // 0x3DEF90
    void SwitchRoadsOffInArea(float minX, float maxX, float minY,
                              float maxY, float minZ, float maxZ,
                              bool bOff, bool bCars,
                              bool bUnk);          // 0x3DF03C
    void TidyUpNodeSwitchesAfterMission();         // 0x3DF274
    void SwitchPedRoadsOffInArea(float minX, float maxX, float minY,
                                 float maxY, float minZ, float maxZ,
                                 bool bOff, bool bUnk); // 0x3DF290
    void SwitchRoadsOffInAreaForOneRegion(float minX, float maxX,
                                          float minY, float maxY,
                                          float minZ, float maxZ, bool bOff,
                                          bool bCars, int32 region,
                                          bool bUnk); // 0x3DB870
    void SwitchRoadsInAngledArea(float, float, float, float, float,
                                 float, float, uint8, uint8); // 0x3DF494 (empty)
    void SwitchOffNodeAndNeighbours(CPathNode* node, CPathNode** list,
                                    CPathNode** listEnd, bool bOff,
                                    bool bCars);   // 0x3DF2BC
    int32 CountNeighboursToBeSwitchedOff(CPathNode* node); // 0x3DF498
    bool ThisNodeHasToBeSwitchedOff(CPathNode* node);      // 0x3DF2A0
    void MarkRoadNodeAsDontWander(float x, float y, float z); // 0x3DF514
    void UnMarkAllRoadNodesAsDontWander();         // 0x3DF588
    void MarkRoadsBetweenLevelsInArea(float, float, float, float, float,
                                      float);      // 0x3DF610 (empty)
    void PedMarkRoadsBetweenLevelsInArea(float, float, float, float,
                                         float, float); // 0x3DF614 (empty)
    void MarkRoadsBetweenLevelsNodeAndNeighbours(int32); // 0x3DF618 (empty)
    bool TestForPedTrafficLight(CNodeAddress from,
                                CNodeAddress to);  // 0x3DF61C
    bool TestCrossesRoad(CNodeAddress from, CNodeAddress to); // 0x3DF8A0
    int32 FindRegionForCoors(float x, float y);    // 0x3DD5A4
    int32 FindXRegionForCoors(float x);            // 0x3DDE7C
    int32 FindYRegionForCoors(float y);            // 0x3DDEAC
    float FindXCoorsForRegion(int32 region);       // 0x3DDEDC
    float FindYCoorsForRegion(int32 region);       // 0x3DDEF8
    void FindStartPointOfRegion(int32 regionX, int32 regionY, float& x,
                                float& y);         // 0x3DF948
    void SetLinksBridgeLights(float minX, float maxX, float minY,
                              float maxY, bool bOn); // 0x3DF974
    CVector FindNodeCoorsForScript(CNodeAddress node, bool* pFound); // 0x3DFA3C
    CVector FindNodeCoorsForScript(CNodeAddress from, CNodeAddress to,
                                   float* pDist, bool* pFound); // 0x3DFC10
    bool Save();                                   // 0x57F1F8
    bool Load();                                   // 0x57F2A0
    CVector TakeWidthIntoAccountForWandering(CNodeAddress node,
                                             uint16 linkIndex); // 0x3DFF14
    void TakeWidthIntoAccountForCoors(CNodeAddress from, CNodeAddress to,
                                      uint16 linkIndex, float* pX,
                                      float* pY);  // 0x3DFFC0
    bool IsRegionLoaded(CNodeAddress addr) {
        return pNodes[addr.Region] != nullptr;
    }
    bool IsRegionLoaded(CLinkAddress addr) {
        return pLinks[addr.GetRegion()] != nullptr;
    }
    CPathNode* FindNodePointer(CNodeAddress addr) {
        return &pNodes[addr.Region][addr.Index];
    }
    CCarPathLink* FindLinkPointer(CLinkAddress addr) {
        return &pLinks[addr.GetRegion()][addr.GetIndex()];
    }
    void MarkRegionsForCoors(CVector coors, float radius); // 0x3E00C4
    void SetPathsNeededAtPosition(const CVector& coors);   // 0x3E01E0
    void UpdateStreaming(bool bForce);             // 0x3E0208
    void MakeRequestForNodesToBeLoaded(float minX, float maxX, float minY,
                                       float maxY); // 0x3E0858
    void ReleaseRequestedNodes();                  // 0x3DB464
    bool HaveRequestedNodesBeenLoaded();           // 0x3E088C
    void LoadSceneForPathNodes(CVector coors);     // 0x3E0AAC
    void StartNewInterior(uint32 interiorId);      // 0x3E0D68
    CNodeAddress AddNodeToNewInterior(float x, float y, float z,
                                      bool bUnk, int8 a, int8 b, int8 c,
                                      int8 d, int8 e, int8 f); // 0x3E0DC8
    void AddInteriorLink(int32 from, int32 to);    // 0x3E0E54
    void AddInteriorLinkToExternalNode(int32 node,
                                       CNodeAddress addr); // 0x3E0ED0
    void RemoveInteriorLinks(int32 node);          // 0x3E0F04
    CNodeAddress FindNearestExteriorNodeToInteriorNode(int32 node); // 0x3E0FCC
    void CompleteNewInterior(CNodeAddress* pAddr); // 0x3E124C
    void AddDynamicLinkBetween2Nodes(CNodeAddress a,
                                     CNodeAddress b); // 0x3E1910
    void AddDynamicLinkBetween2Nodes_For1Node(CNodeAddress a,
                                              CNodeAddress b); // 0x3E1954
    void RemoveInterior(uint32 interiorId);        // 0x3E1CAC
    CNodeAddress ReturnInteriorNodeIndex(uint32 interiorId,
                                         int32 index); // 0x3E21EC
    CLinkAddress FindLinkBetweenNodes(CNodeAddress a,
                                      CNodeAddress b); // 0x3E22C4
    CVector FindParkingNodeInArea(float minX, float maxX, float minY,
                                  float maxY, float minZ,
                                  float maxZ);     // 0x3E2360
    bool AreNodesLoadedForArea(float minX, float maxX, float minY,
                               float maxY);        // 0x3E09AC
    bool IsWaterNodeNearby(CVector coors, float radius); // 0x3E0CCC
};
VALIDATE_SIZE(CPathFind, 0x4CA8);
VALIDATE_OFFSET(CPathFind, apHashTable, 0x8);
VALIDATE_OFFSET(CPathFind, pNodes, 0x1008);
VALIDATE_OFFSET(CPathFind, pLinks, 0x1248);
VALIDATE_OFFSET(CPathFind, pAdjacentNodes, 0x1488);
VALIDATE_OFFSET(CPathFind, pAdjacentNodesDist, 0x16C8);
VALIDATE_OFFSET(CPathFind, pAdjacentNodesFlags, 0x1908);
VALIDATE_OFFSET(CPathFind, pAdjacentLinks, 0x1B48);
VALIDATE_OFFSET(CPathFind, pTNodes, 0x1D88);
VALIDATE_OFFSET(CPathFind, NumNodes, 0x1FC8);
VALIDATE_OFFSET(CPathFind, OldAdjNodeIndex, 0x2568);
VALIDATE_OFFSET(CPathFind, NewAdjNodeIndex, 0x3568);
VALIDATE_OFFSET(CPathFind, NodesOnListDuringPathfinding, 0x4568);
VALIDATE_OFFSET(CPathFind, InteriorID, 0x456C);
VALIDATE_OFFSET(CPathFind, NumNodeSwitches, 0x458C);
VALIDATE_OFFSET(CPathFind, NodeSwitches, 0x4590);
VALIDATE_OFFSET(CPathFind, bActiveRequestForRegions, 0x4C90);
VALIDATE_OFFSET(CPathFind, RequestMinX, 0x4C94);

extern CPathFind ThePaths;            // 0x9869C0
extern CNodeAddress EmptyNodeAddress; // 0x98B688

// pathfind.cpp free helpers (ledger symbols).
void BitfieldError(char* file, char* expr, int32 line); // 0x3DB3D4 (empty)
template <typename T>
void SwapEndianness(T* p); // only CPathNode instantiation, 0x3DB3D8 (empty)
void MakeSureLinkExists(int8 from, int8 to);            // 0x3E1030
void SetOneAdjacentNodeForThisNode(int32 node, int8 slot, int32 region,
                                   int32 index, int32 dist,
                                   int32& count);       // 0x3E1110
