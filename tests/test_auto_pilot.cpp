// Host tests for AutoPilot.cpp (CAutoPilot, 2 ledger symbols).
// Weak functional stubs for symbols already reversed elsewhere
// come first (out-of-line, so the real TUs win when linked
// into gtarev and these win over tests/collision_stubs.cpp's
// weak-inert stubs by link order): CTimer::m_snTimeInMilliseconds
// (Core/Timer.cpp), ThePaths + CCarPathLink::OneWayLaneOffset
// (Core/PathFind.cpp), CCurves::CalcSpeedScaleFactor
// (Control/Curves.cpp). No not-yet-reversed externals, no
// libc/libm/std::/new/delete or vtable/typeinfo stubs, and no
// vptr is asserted (CAutoPilot has none). Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_auto_pilot.cpp
//       source/game/Vehicles/AutoPilot.cpp -o /tmp/test_auto_pilot
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Control/Curves.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Vehicles/AutoPilot.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// --- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;

// ThePaths storage (original C symbol, pNodes +0x1008,
// pLinks +0x1248); sized to cover both pointer arrays.
__attribute__((weak)) alignas(16) char thePathsStorage[0x1488]
    asm("ThePaths");

// Layout-identical local copy (see AutoPilot.cpp); the body
// mirrors the reversed OneWayLaneOffset formula and records
// the call order.
struct CCarPathLink {
    int16 CoorsX;
    int16 CoorsY;
    CNodeAddress Node1;
    int8 DirXb;
    int8 DirYb;
    uint8 Width;
    uint8 LanesTo : 3;
    uint8 LanesFro : 3;
    uint8 m_padBits : 2;
    uint8 m_pad[2];
    float OneWayLaneOffset();
};
static const CCarPathLink* laneOffsetCalls[4];
static int laneOffsetCallCount = 0;
__attribute__((weak)) float CCarPathLink::OneWayLaneOffset() {
    if (laneOffsetCallCount < 4)
        laneOffsetCalls[laneOffsetCallCount] = this;
    ++laneOffsetCallCount;
    if (LanesTo != 0 && LanesFro != 0)
        return Width / 86.4f + 0.5f;
    if (LanesTo == 0)
        return 0.5f - LanesFro * 0.5f;
    return 0.5f - LanesTo * 0.5f;
}

// Recording stub: returns a test-controlled scale factor.
static float scaleResult = 0.0f;
static int scaleCalls = 0;
static CVector scaleStart, scaleEnd;
static float scaleDirs[4];
__attribute__((weak)) float CCurves::CalcSpeedScaleFactor(
    const CVector& startCoors, const CVector& endCoors,
    float startDirX, float startDirY, float endDirX,
    float endDirY) {
    ++scaleCalls;
    scaleStart = startCoors;
    scaleEnd = endCoors;
    scaleDirs[0] = startDirX;
    scaleDirs[1] = startDirY;
    scaleDirs[2] = endDirX;
    scaleDirs[3] = endDirY;
    return scaleResult;
}

// --- helpers ---------------------------------------------------
static void* nodesSlot(uint32 region) {
    return At<void*>(thePathsStorage, 0x1008 + region * 8);
}
static void setNodes(uint32 region, void* p) {
    At<void*>(thePathsStorage, 0x1008 + region * 8) = p;
}
static void setLinks(uint32 region, CCarPathLink* p) {
    At<CCarPathLink*>(thePathsStorage, 0x1248 + region * 8) = p;
}

int main() {
    // ---- RemoveOnePathNode ----
    {
        CAutoPilot ap{};
        for (int i = 0; i < 8; ++i)
            ap.aPathNodeList[i] = CNodeAddress(
                static_cast<uint16>(i), static_cast<uint16>(i * 10));
        ap.NumPathNodes = 3;
        CAutoPilotRemoveOnePathNode(&ap);
        CHECK(ap.NumPathNodes == 2);
        CHECK(ap.aPathNodeList[0].Region == 1);
        CHECK(ap.aPathNodeList[1].Region == 2);
        CHECK(ap.aPathNodeList[2].Region == 2); // not cleared
        CAutoPilotRemoveOnePathNode(&ap);
        CHECK(ap.NumPathNodes == 1);
        CHECK(ap.aPathNodeList[0].Region == 2);
        CAutoPilotRemoveOnePathNode(&ap); // 1 -> 0, no shift
        CHECK(ap.NumPathNodes == 0);
        CHECK(ap.aPathNodeList[0].Region == 2);
        CAutoPilotRemoveOnePathNode(&ap); // quirk: 0 -> -1
        CHECK(ap.NumPathNodes == -1);
        ap.NumPathNodes = -5;
        CAutoPilotRemoveOnePathNode(&ap);
        CHECK(ap.NumPathNodes == -6);
        // Full list shifts all the way down.
        for (int i = 0; i < 8; ++i)
            ap.aPathNodeList[i] = CNodeAddress(
                static_cast<uint16>(i), static_cast<uint16>(i));
        ap.NumPathNodes = 8;
        CAutoPilotRemoveOnePathNode(&ap);
        CHECK(ap.NumPathNodes == 7);
        for (int i = 0; i < 7; ++i)
            CHECK(ap.aPathNodeList[i].Region == i + 1);
        CHECK(ap.aPathNodeList[7].Region == 7);
    }

    // ---- ModifySpeed: guard (pNodes not loaded) ----
    {
        std::memset(thePathsStorage, 0, sizeof(thePathsStorage));
        CAutoPilot ap{};
        ap.OldLink.Address = (1 << 10) | 2;
        ap.NewLink.Address = (2 << 10) | 3;
        ap.TimeToLeaveLink = 9000;
        ap.TimeToGetToNextLink = 2000;
        CTimer::m_snTimeInMilliseconds = 10000;
        laneOffsetCallCount = 0;
        scaleCalls = 0;
        ap.ModifySpeed(-3.0f); // floored, timing untouched
        CHECK(ap.ActualSpeed == 0.01f);
        CHECK(ap.TimeToLeaveLink == 9000);
        CHECK(ap.TimeToGetToNextLink == 2000);
        CHECK(laneOffsetCallCount == 0 && scaleCalls == 0);
        ap.ModifySpeed(5.0f);
        CHECK(ap.ActualSpeed == 5.0f);
        ap.ModifySpeed(std::numeric_limits<float>::quiet_NaN());
        CHECK(ap.ActualSpeed == 0.01f); // fmaxnm quirk
        // Old region loaded, new region not: still skipped.
        static char dummyNode;
        setNodes(1, &dummyNode);
        ap.ModifySpeed(7.0f);
        CHECK(ap.ActualSpeed == 7.0f);
        CHECK(ap.TimeToGetToNextLink == 2000);
        CHECK(laneOffsetCallCount == 0 && scaleCalls == 0);
        CHECK(nodesSlot(2) == nullptr);
    }

    // ---- ModifySpeed: full rescale ----
    {
        std::memset(thePathsStorage, 0, sizeof(thePathsStorage));
        static char dummyNode;
        static CCarPathLink oldLinks[4]{};
        static CCarPathLink newLinks[4]{};
        setNodes(1, &dummyNode);
        setNodes(2, &dummyNode);
        setLinks(1, oldLinks);
        setLinks(2, newLinks);
        // Old link (index 2): coors (10, 20), dir (1, 0),
        // lane offset 0.5 (Width 0, lanes both ways).
        oldLinks[2].CoorsX = 80;
        oldLinks[2].CoorsY = 160;
        oldLinks[2].DirXb = 100;
        oldLinks[2].DirYb = 0;
        oldLinks[2].LanesTo = 1;
        oldLinks[2].LanesFro = 1;
        // New link (index 3): coors (30, 10), dir (0, 1).
        newLinks[3].CoorsX = 240;
        newLinks[3].CoorsY = 80;
        newLinks[3].DirXb = 0;
        newLinks[3].DirYb = 100;
        newLinks[3].LanesTo = 1;
        newLinks[3].LanesFro = 1;

        CAutoPilot ap{};
        ap.OldLink.Address = (1 << 10) | 2;
        ap.NewLink.Address = (2 << 10) | 3;
        ap.InvertDirOldLink = 1;
        ap.InvertDirNewLink = -1;
        ap.OldLane = 0;
        ap.NewLane = 1;
        ap.TimeToLeaveLink = 9000;
        ap.TimeToGetToNextLink = 2000;
        CTimer::m_snTimeInMilliseconds = 10000; // fraction 0.5
        laneOffsetCallCount = 0;
        scaleCalls = 0;
        scaleResult = 60.0f;
        ap.ModifySpeed(20.0f);
        CHECK(ap.ActualSpeed == 20.0f);
        CHECK(laneOffsetCallCount == 2);
        CHECK(laneOffsetCalls[0] == &oldLinks[2]);
        CHECK(laneOffsetCalls[1] == &newLinks[3]);
        CHECK(scaleCalls == 1);
        // laneOld = 0.5*5.4 = 2.7; pointOld = (10, 2.7-20).
        CHECK_NEAR(scaleStart.x, 10.0f);
        CHECK_NEAR(scaleStart.y, -17.3f);
        CHECK(scaleStart.z == 0.0f);
        // laneNew = 1.5*5.4 = 8.1, invert -1:
        // pointNew = (30-8.1, -10).
        CHECK_NEAR(scaleEnd.x, 21.9f);
        CHECK_NEAR(scaleEnd.y, -10.0f);
        CHECK(scaleEnd.z == 0.0f);
        CHECK_NEAR(scaleDirs[0], 1.0f);
        CHECK_NEAR(scaleDirs[1], 0.0f);
        CHECK_NEAR(scaleDirs[2], 0.0f);
        CHECK_NEAR(scaleDirs[3], -1.0f);
        // duration = (1000/20)*60 = 3000;
        // leave = 10000 - 0.5*3000 = 8500.
        CHECK(ap.TimeToGetToNextLink == 3000);
        CHECK(ap.TimeToLeaveLink == 8500);

        // Truncation toward zero + unclamped fraction (> 1):
        // elapsed 4000 of old 2000 -> fraction 2.
        ap.TimeToLeaveLink = 6000;
        ap.TimeToGetToNextLink = 2000;
        scaleResult = 33.0f;
        ap.ModifySpeed(16.0f); // (1000/16)*33 = 2062.5 -> 2062
        CHECK(ap.TimeToGetToNextLink == 2062);
        CHECK(ap.TimeToLeaveLink == 10000 - 2 * 2062);
    }

    if (failures == 0)
        std::printf("test_auto_pilot: all checks passed\n");
    return failures ? 1 : 0;
}
