// Host tests for CPathFind (reversed, not verified on device).
#include "../source/game/Core/PathFind.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// --- External stubs (asm-label names used by PathFind.cpp) ---
// Weak where the symbol is already reversed in the repo.
extern "C" {
void* stub_Malloc(std::size_t n) __asm__("_ZN10CMemoryMgr6MallocEm");
void* stub_Malloc(std::size_t n) { return std::malloc(n); }
void stub_Free(void* p) __asm__("_ZN10CMemoryMgr4FreeEPv");
void stub_Free(void* p) { std::free(p); }
__attribute__((weak)) void stub_Suspend() __asm__("_ZN6CTimer7SuspendEv");
__attribute__((weak)) void stub_Suspend() {}
__attribute__((weak)) void stub_Resume() __asm__("_ZN6CTimer6ResumeEv");
__attribute__((weak)) void stub_Resume() {}
uint32 stub_TimerMs __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_TimerPrevMs
    __asm__("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
int32 g_requestedModel = -1, g_requestedFlags = -1, g_removedModel = -1;
void stub_RequestModel(int32 m, int32 f)
    __asm__("_ZN10CStreaming12RequestModelEii");
void stub_RequestModel(int32 m, int32 f) {
    g_requestedModel = m;
    g_requestedFlags = f;
}
void stub_RemoveModel(int32 m) __asm__("_ZN10CStreaming11RemoveModelEi");
void stub_RemoveModel(int32 m) { g_removedModel = m; }
void* stub_RwOpen(int32, int32, const void*)
    __asm__("_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv");
void* stub_RwOpen(int32, int32, const void*) { return nullptr; }
void stub_RwClose(void*, void*) __asm__("_Z13RwStreamCloseP8RwStreamPv");
void stub_RwClose(void*, void*) {}
uint32 stub_RwRead(void*, void*, uint32)
    __asm__("_Z12RwStreamReadP8RwStreamPvj");
uint32 stub_RwRead(void*, void*, uint32) { return 0; }
void stub_RwReadInt32(void*, int32*, uint32)
    __asm__("_Z17RwStreamReadInt32P8RwStreamPij");
void stub_RwReadInt32(void*, int32* p, uint32) { *p = 0; }
void* stub_FindPlayerPed(int32) __asm__("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32) { return nullptr; }
CVector stub_FindPlayerCoors(int32) __asm__("_Z15FindPlayerCoorsi");
CVector stub_FindPlayerCoors(int32) { return CVector(); }
float stub_DistToLineSqr(const CVector* a, const CVector* b,
                         const CVector* p)
    __asm__("_ZN10CCollision13DistToLineSqrEPK7CVectorS2_S2_");
float stub_DistToLineSqr(const CVector* a, const CVector* b,
                         const CVector* p) {
    float abx = b->x - a->x, aby = b->y - a->y, abz = b->z - a->z;
    float apx = p->x - a->x, apy = p->y - a->y, apz = p->z - a->z;
    float lenSq = abx * abx + aby * aby + abz * abz;
    float t = lenSq > 0 ? (apx * abx + apy * aby + apz * abz) / lenSq : 0;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    float dx = apx - abx * t, dy = apy - aby * t, dz = apz - abz * t;
    return dx * dx + dy * dy + dz * dz;
}
bool stub_IsSphereVisible(void*, const CVector&, float)
    __asm__("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
bool stub_IsSphereVisible(void*, const CVector&, float) { return true; }
void stub_TransformPoints(void*, const void*, int32, const void*)
    __asm__("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void stub_TransformPoints(void*, const void*, int32, const void*) {}
__attribute__((weak)) float stub_FindGroundZ(float, float, float z,
                                             bool* found, void**)
    __asm__("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
__attribute__((weak)) float stub_FindGroundZ(float, float, float z,
                                             bool* found, void**) {
    *found = true;
    return z - 2.0f;
}
static uint8 g_saveBuf[4096];
static int32 g_saveLen = 0, g_loadPos = 0;
void stub_SaveData(void* p, int32 n)
    __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void stub_SaveData(void* p, int32 n) {
    std::memcpy(g_saveBuf + g_saveLen, p, n);
    g_saveLen += n;
}
void stub_LoadData(void* p, int32 n)
    __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void stub_LoadData(void* p, int32 n) {
    std::memcpy(p, g_saveBuf + g_loadPos, n);
    g_loadPos += n;
}
float stub_NearClip __asm__("_ZN5CDraw13ms_fNearClipZE");
float stub_FarClip __asm__("_ZN5CDraw12ms_fFarClipZE");
uint8 stub_TheCamera[8192] __asm__("TheCamera");
void* stub_VehiclePool __asm__("_ZN6CPools15ms_pVehiclePoolE");
char stub_gString[352] __asm__("gString");
} // extern "C"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            g_failures++;                                               \
        }                                                               \
    } while (0)

// Build a tiny graph in region 36 (centre): 3 car nodes in a line
// (0,0)-(10,0)-(20,0), 1 ped node, adjacency both ways, dist 10.
static CPathNode g_nodes[4];
static CNodeAddress g_adj[8];
static uint8 g_adjDist[8];
static uint8 g_adjFlags[8];
static CLinkAddress g_adjLinks[8];
static CCarPathLink g_links[1];

static void SetupGraph(CPathFind& pf) {
    std::memset(&pf, 0, sizeof(pf));
    std::memset(g_nodes, 0, sizeof(g_nodes));
    pf.Init();
    const int32 region = 36;
    pf.pNodes[region] = g_nodes;
    pf.pAdjacentNodes[region] = g_adj;
    pf.pAdjacentNodesDist[region] = g_adjDist;
    pf.pAdjacentNodesFlags[region] = g_adjFlags;
    pf.pAdjacentLinks[region] = g_adjLinks;
    pf.pLinks[region] = g_links;
    pf.NumNodes[region] = 4;
    pf.NumNodesCarNodes[region] = 3;
    pf.NumNodesPedNodes[region] = 1;
    pf.NumCarPathLinks[region] = 1;
    pf.NumAdjNodesOnList[region] = 4;
    auto setNode = [&](int32 i, float x, float y, int32 adjStart,
                       int32 adjCount) {
        CPathNode& n = g_nodes[i];
        n.CoorsX = static_cast<int16>(x * 8);
        n.CoorsY = static_cast<int16>(y * 8);
        n.CoorsZ = 0;
        n.DistanceToTarget = 0x7FFE;
        n.IndexAdjacentNodes = static_cast<int16>(adjStart);
        n.Address = CNodeAddress(region, static_cast<uint16>(i));
        n.Width = 8;
        n.Group = 1;
        n.NumberAdjNodes = static_cast<uint8>(adjCount);
        n.Density = 15;
    };
    setNode(0, 0, 0, 0, 1);
    setNode(1, 10, 0, 1, 2);
    setNode(2, 20, 0, 3, 1);
    setNode(3, 0, 10, 4, 0);
    g_adj[0] = CNodeAddress(region, 1);
    g_adj[1] = CNodeAddress(region, 0);
    g_adj[2] = CNodeAddress(region, 2);
    g_adj[3] = CNodeAddress(region, 1);
    for (int32 i = 0; i < 8; i++) {
        g_adjDist[i] = 10;
        g_adjFlags[i] = 0;
        g_adjLinks[i] = CLinkAddress(static_cast<uint16>(region << 10));
    }
    g_adjFlags[0] = 3; // crosses road + ped traffic light
    std::memset(g_links, 0, sizeof(g_links));
    g_links[0].Node1 = CNodeAddress(region, 0);
    g_links[0].LanesTo = 1;
    g_links[0].LanesFro = 1;
    g_links[0].Width = 86;
}

int main() {
    std::srand(12345);
    CPathFind& pf = ThePaths;
    SetupGraph(pf);

    // Region math.
    CHECK(pf.FindRegionForCoors(0, 0) == 36);
    CHECK(pf.FindXRegionForCoors(-4000) == 0);
    CHECK(pf.FindXRegionForCoors(4000) == 7);
    CHECK(pf.FindXCoorsForRegion(4) == 0.0f);
    float sx, sy;
    pf.FindStartPointOfRegion(4, 4, sx, sy);
    CHECK(sx == 0.0f && sy == 0.0f);

    // Closest node / adjacency / flags.
    CNodeAddress near = pf.FindNodeClosestToCoors(
        CVector(9, 1, 0), 0, 999999.875f, false, false, false, false,
        false);
    CHECK(near.Region == 36 && near.Index == 1);
    CHECK(pf.These2NodesAreAdjacent(CNodeAddress(36, 0),
                                    CNodeAddress(36, 1)));
    CHECK(!pf.These2NodesAreAdjacent(CNodeAddress(36, 0),
                                     CNodeAddress(36, 2)));
    CHECK(pf.TestCrossesRoad(CNodeAddress(36, 0), CNodeAddress(36, 1)));
    CHECK(pf.TestForPedTrafficLight(CNodeAddress(36, 0),
                                    CNodeAddress(36, 1)));
    CLinkAddress link =
        pf.FindLinkBetweenNodes(CNodeAddress(36, 0), CNodeAddress(36, 1));
    CHECK(link.GetRegion() == 36 && link.GetIndex() == 0);

    // Path search 0 -> 2.
    CNodeAddress out[8];
    int16 count = -1;
    float dist = -1;
    pf.DoPathSearch(0, CVector(0, 0, 0), CNodeAddress(36, 0),
                    CVector(20, 0, 0), out, &count, 8, &dist,
                    999999.875f, nullptr, 999999.875f, false,
                    CNodeAddress(0xFFFF, 0), false, false);
    CHECK(count == 3);
    CHECK(out[0].Index == 0 && out[1].Index == 1 && out[2].Index == 2);
    CHECK(dist == 20.0f);
    CHECK(g_nodes[0].DistanceToTarget == 0x7FFE); // cleared

    // ComputeRoute.
    CNodeRoute route;
    pf.ComputeRoute(0, CVector(0, 0, 0), CVector(20, 0, 0),
                    CNodeAddress(36, 0), route);
    CHECK(route.m_iRouteSize == 3);

    // Add/RemoveNodeToList.
    pf.NodesOnListDuringPathfinding = 0;
    std::memset(pf.apHashTable, 0, sizeof(pf.apHashTable));
    pf.AddNodeToList(&g_nodes[0], 5);
    pf.AddNodeToList(&g_nodes[1], 517); // same bucket 5
    CHECK(pf.NodesOnListDuringPathfinding == 2);
    CHECK(pf.apHashTable[5] == &g_nodes[1]);
    pf.RemoveNodeFromList(&g_nodes[1]);
    CHECK(pf.apHashTable[5] == &g_nodes[0]);
    pf.RemoveNodeFromList(&g_nodes[0]);
    CHECK(pf.NodesOnListDuringPathfinding == 0);

    // Switch roads off/on in area + recorded switch + save/load.
    pf.SwitchRoadsOffInArea(-5, 15, -5, 5, -5, 5, true, true, false);
    CHECK(g_nodes[0].SwitchedOff == 1);
    CHECK(g_nodes[1].SwitchedOff == 1);
    CHECK(g_nodes[2].SwitchedOff == 0);
    CHECK(pf.NumNodeSwitches == 1);
    g_saveLen = 0;
    CHECK(pf.Save());
    pf.NumNodeSwitches = 0;
    g_loadPos = 0;
    CHECK(pf.Load());
    CHECK(pf.NumNodeSwitches == 1);
    CHECK(pf.NodeSwitches[0].MaxX == 15.0f);
    pf.SwitchRoadsOffInArea(-5, 15, -5, 5, -5, 5, false, true, false);
    CHECK(g_nodes[0].SwitchedOff == 0);
    pf.TidyUpNodeSwitchesAfterMission();
    CHECK(pf.NumNodeSwitches <= 54);

    // OneWayLaneOffset.
    CCarPathLink l{};
    l.LanesTo = 1;
    l.LanesFro = 1;
    l.Width = 86;
    CHECK(std::fabs(l.OneWayLaneOffset() - (86 / 86.4f + 0.5f)) < 1e-6f);
    l.LanesTo = 0;
    l.LanesFro = 2;
    CHECK(l.OneWayLaneOffset() == -0.5f);

    // Interior build/complete/remove.
    pf.StartNewInterior(777);
    CNodeAddress a0 = pf.AddNodeToNewInterior(0, 0, 1000, false, -1, -1,
                                              -1, -1, -1, -1);
    pf.AddNodeToNewInterior(10, 0, 1000, true, -1, -1, -1, -1, -1, -1);
    CHECK(a0.Region == 64 && a0.Index == 0);
    pf.AddInteriorLink(0, 1);
    pf.CompleteNewInterior(nullptr);
    CHECK(pf.pNodes[64] != nullptr);
    CHECK(pf.NumNodes[64] == 2);
    CHECK(pf.pNodes[64][0].NumberAdjNodes == 1);
    CHECK(pf.pNodes[64][0].InteriorNode == 1);
    CHECK(pf.pNodes[64][1].DontWanderHere == 1);
    CNodeAddress ret = pf.ReturnInteriorNodeIndex(777, 1);
    CHECK(ret.Region == 64 && ret.Index == 1);
    pf.RemoveInterior(777);
    CHECK(pf.pNodes[64] == nullptr);
    CHECK(pf.InteriorID[0] == 0xFFFFFFFFu);

    // Streaming request for centre region.
    g_requestedModel = -1;
    pf.pNodes[36] = nullptr;
    pf.MakeRequestForNodesToBeLoaded(-10, 10, -10, 10);
    CHECK(g_requestedModel == 25511 + 36);
    CHECK(g_requestedFlags == 4);
    CHECK(!pf.HaveRequestedNodesBeenLoaded());
    pf.ReleaseRequestedNodes();
    CHECK(!pf.bActiveRequestForRegions);

    if (g_failures == 0)
        std::printf("test_path_find: all checks passed\n");
    return g_failures ? 1 : 0;
}
