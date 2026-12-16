// Host tests for CStuckCarCheck (reversed, NOT verified on
// device). Externals stubbed here; all are already reversed in
// other repo files (Camera.cpp, World.cpp, CarCtrl.cpp,
// Matrix.cpp, Entity.cpp, PathFind.cpp, Pools.cpp, Timer.cpp,
// ModelInfo.cpp), so their stubs are weak, attribute in front of
// the out-of-line definition.
#include "../source/game/Control/StuckCarCheck.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/PathFind.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording stubs ----
static bool g_boundVisible;   // IsSphereVisible, radius != 4
static int g_warpVisibleLeft; // IsSphereVisible, radius == 4
static int g_sphereCalls;
static float g_sphereRadius;
static CVector g_sphereCentre;
WEAK bool CCamera::IsSphereVisible(const CVector& centre,
                                   float radius) {
    g_sphereCalls++;
    g_sphereCentre = centre;
    g_sphereRadius = radius;
    if (radius == 4.0f && g_warpVisibleLeft > 0) {
        g_warpVisibleLeft--;
        return true;
    }
    return radius != 4.0f && g_boundVisible;
}

static int16 g_missionCount;
static int g_missionCalls;
static CVector g_cubeMin, g_cubeMax;
WEAK void StubFindMission(const CVector&, const CVector&, int16*,
                          int16, CEntity**, bool, bool, bool)
    asm("_ZN6CWorld35FindMissionEntitiesIntersectingCubeERK7CVectorS2_PssPP7CEntitybbb");
WEAK void StubFindMission(const CVector& min, const CVector& max,
                          int16* count, int16 maxCount,
                          CEntity** entities, bool vehicles,
                          bool peds, bool objects) {
    g_missionCalls++;
    g_cubeMin = min;
    g_cubeMax = max;
    CHECK(maxCount == 2 && !entities && vehicles && peds && objects);
    *count = g_missionCount;
}

static int g_setCoordsCalls;
static float g_setCoords[3];
WEAK void StubSetCoords(CVehicle*, float, float, float, uint8, uint8)
    asm("_ZN8CCarCtrl20SetCoordsOfScriptCarEP8CVehiclefffhh");
WEAK void StubSetCoords(CVehicle*, float x, float y, float z,
                        uint8 clearOrientation, uint8 addOffset) {
    g_setCoordsCalls++;
    g_setCoords[0] = x;
    g_setCoords[1] = y;
    g_setCoords[2] = z;
    CHECK(clearOrientation == 1 && addOffset == 1);
}

static int g_rotateCalls;
static float g_rotateAngle;
static CMatrix* g_rotateThis;
WEAK void CMatrix::SetRotateZOnly(float angle) {
    g_rotateCalls++;
    g_rotateAngle = angle;
    g_rotateThis = this;
}

WEAK CVector CEntity::GetBoundCentre() const {
    return CVector(100.0f, 200.0f, 300.0f);
}

static int g_nthCalls;
static int32 g_nthSeen[8];
WEAK CNodeAddress CPathFind::FindNthNodeClosestToCoors(
    CVector coors, uint8 type, float maxDist, bool bSwitchedOff,
    bool bWater, int32 nth, bool bInterior, bool bUnk,
    CNodeAddress* pResult) {
    (void)coors;
    if (g_nthCalls < 8)
        g_nthSeen[g_nthCalls] = nth;
    g_nthCalls++;
    CHECK(type == 0 && maxDist == 999999.875f && !bSwitchedOff &&
          bWater && !bInterior && !bUnk && !pResult);
    return CNodeAddress(3, static_cast<uint16>(nth));
}

static bool g_nodeFound;
WEAK CVector CPathFind::FindNodeCoorsForScript(CNodeAddress node,
                                               bool* pFound) {
    *pFound = g_nodeFound;
    return CVector(10.0f * node.Index, 20.0f, 30.0f);
}

static bool g_pairFound;
static CNodeAddress g_pairFrom, g_pairTo;
WEAK CVector CPathFind::FindNodeCoorsForScript(CNodeAddress from,
                                               CNodeAddress to,
                                               float* pDist,
                                               bool* pFound) {
    g_pairFrom = from;
    g_pairTo = to;
    *pDist = 180.0f;
    *pFound = g_pairFound;
    return CVector(1.0f, 2.0f, 3.0f);
}

WEAK float CPathFind::FindNodeOrientationForCarPlacement(
    CNodeAddress) {
    return 90.0f;
}

WEAK uint32 CTimer::m_snTimeInMilliseconds;
WEAK CVehiclePool* CPools::ms_pVehiclePool;
alignas(16) WEAK char g_theCamera[sizeof(CCamera)] asm("TheCamera");
alignas(16) WEAK char g_thePaths[sizeof(CPathFind)] asm("ThePaths");
WEAK void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// ---- fake vehicle pool ----
alignas(16) static char g_poolStorage[4 * 0xC68];
static uint8 g_poolFlags[4];
static CVehiclePool g_pool;
static void* g_vtable[67];
static int g_stepOutCalls;
static bool g_stepOut;
static bool CanPedStepOutCarStub(void*, bool check) {
    g_stepOutCalls++;
    CHECK(!check);
    return g_stepOut;
}
alignas(16) static char g_modelInfo[0x40];
alignas(16) static char g_colModel[0x40];
alignas(16) static char g_matrix[sizeof(CMatrix)];

template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

static char* VehicleSlot(int index) {
    return g_poolStorage + index * 0xC68;
}

// Fresh vehicle in pool slot `index`, handle (index<<8)|flag.
static int32 SetupVehicle(int index, uint8 flag, CVector pos,
                          bool withDriver) {
    char* veh = VehicleSlot(index);
    std::memset(veh, 0, 0xC68);
    At<void**>(veh, 0) = g_vtable;
    At<CVector>(veh, 0x08) = pos;      // m_transform.m_translate
    At<int16>(veh, 0x32) = 5;          // m_nModelIndex
    At<CNodeAddress>(veh, 0x4C0) = CNodeAddress(1, 2);
    At<CNodeAddress>(veh, 0x4C4) = CNodeAddress(3, 4);
    if (withDriver)
        At<void*>(veh, 0x5A0) = veh;   // pDriver (non-null)
    g_poolFlags[index] = flag;
    return (index << 8) | flag;
}

static void ResetGlobals() {
    g_boundVisible = false;
    g_warpVisibleLeft = 0;
    g_sphereCalls = 0;
    g_missionCount = 0;
    g_missionCalls = 0;
    g_setCoordsCalls = 0;
    g_rotateCalls = 0;
    g_nthCalls = 0;
    g_nodeFound = true;
    g_pairFound = true;
    g_stepOutCalls = 0;
    g_stepOut = true;
    CTimer::m_snTimeInMilliseconds = 1000;
    std::memset(g_poolStorage, 0, sizeof(g_poolStorage));
    std::memset(g_poolFlags, 0x80, sizeof(g_poolFlags));
    g_pool.m_aStorage =
        reinterpret_cast<CPlane*>(g_poolStorage);
    g_pool.m_aFlags = g_poolFlags;
    CPools::ms_pVehiclePool = &g_pool;
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    At<void*>(g_modelInfo, 0x30) = g_colModel;
    At<float>(g_colModel, 0x24) = 7.0f; // bound sphere radius
    g_modelInfoPtrs[5] = g_modelInfo;
    std::memset(g_matrix, 0, sizeof(g_matrix));
}

int main() {
    for (auto& slot : g_vtable)
        slot = nullptr;
    g_vtable[58] = reinterpret_cast<void*>(&CanPedStepOutCarStub);

    CStuckCarCheck check;
    // Init/Reset: values set, tail padding untouched.
    std::memset(&check, 0xAA, sizeof(check));
    check.Init();
    for (auto& data : check.Cars) {
        CHECK(data.CarID == -1);
        CHECK(data.LastPos.x == -5000.0f &&
              data.LastPos.y == -5000.0f &&
              data.LastPos.z == -5000.0f);
        CHECK(data.LastChecked == -1);
        CHECK(data.StuckRadius == 0.0f && data.CheckTime == 0);
        CHECK(!data.bStuck && !data.bWarpCar &&
              !data.bWarpIfStuckFlag && !data.bWarpIfUpsideDownFlag &&
              !data.bWarpIfInWaterFlag &&
              data.NumberOfNodesToCheck == 0);
        CHECK(data.m_pad22[0] == 0xAA && data.m_pad22[1] == 0xAA);
    }
    CHECK(check.IsCarInStuckCarArray(-1) == 1); // empty matches
    CHECK(check.HasCarBeenStuckForAWhile(-1) == 0);

    // AddCarToCheck: rejects negative / stale handle, fills slot,
    // duplicates allowed, full array is a no-op.
    ResetGlobals();
    check.Init();
    const int32 car = SetupVehicle(1, 7, CVector(10, 20, 30), true);
    check.AddCarToCheck(-1, 5.0f, 2000, 1, 1, 0, 0, 3);
    check.AddCarToCheck(car ^ 1, 5.0f, 2000, 1, 1, 0, 0, 3);
    CHECK(check.IsCarInStuckCarArray(car) == 0);
    check.AddCarToCheck(car, 5.0f, 2000, 1, 1, 0, 1, -2);
    CHECK(check.Cars[0].CarID == car);
    CHECK(check.Cars[0].LastPos.x == 10.0f &&
          check.Cars[0].LastPos.z == 30.0f);
    CHECK(check.Cars[0].LastChecked == 1000);
    CHECK(check.Cars[0].StuckRadius == 5.0f &&
          check.Cars[0].CheckTime == 2000);
    CHECK(check.Cars[0].bStuck == 0 && check.Cars[0].bWarpCar == 1 &&
          check.Cars[0].bWarpIfStuckFlag == 1 &&
          check.Cars[0].bWarpIfUpsideDownFlag == 0 &&
          check.Cars[0].bWarpIfInWaterFlag == 1 &&
          check.Cars[0].NumberOfNodesToCheck == -2);
    check.AddCarToCheck(car, 9.0f, 1, 0, 0, 0, 0, 0); // duplicate
    CHECK(check.Cars[1].CarID == car);
    for (int i = 2; i < 16; ++i)
        check.AddCarToCheck(car, 1.0f, 1, 0, 0, 0, 0, 0);
    check.AddCarToCheck(car, 123.0f, 1, 0, 0, 0, 0, 0); // full
    for (auto& data : check.Cars)
        CHECK(data.StuckRadius != 123.0f);

    // Has/Clear/Remove over duplicates: first vs all.
    check.Cars[0].bStuck = 0;
    check.Cars[1].bStuck = 1;
    CHECK(check.HasCarBeenStuckForAWhile(car) == 0); // first only
    check.Cars[0].bStuck = 3;                        // any nonzero
    CHECK(check.HasCarBeenStuckForAWhile(car) == 1);
    check.ClearStuckFlagForCar(car);
    CHECK(check.Cars[0].bStuck == 0 && check.Cars[1].bStuck == 0);
    check.RemoveCarFromCheck(car);
    CHECK(check.IsCarInStuckCarArray(car) == 0);
    CHECK(check.Cars[0].CarID == -1 && check.Cars[15].CarID == -1);

    // AttemptToWarpVehicle gates.
    ResetGlobals();
    char* veh = VehicleSlot(1);
    SetupVehicle(1, 7, CVector(0, 0, 0), true);
    CVector warpPos(10, 20, 30);
    g_warpVisibleLeft = 1;
    CHECK(!check.AttemptToWarpVehicle(
        reinterpret_cast<CVehicle*>(veh), warpPos, 90.0f));
    CHECK(g_missionCalls == 0 && g_setCoordsCalls == 0);
    g_missionCount = 1;
    CHECK(!check.AttemptToWarpVehicle(
        reinterpret_cast<CVehicle*>(veh), warpPos, 90.0f));
    CHECK(g_cubeMin.x == 6.0f && g_cubeMin.y == 16.0f &&
          g_cubeMin.z == 26.0f && g_cubeMax.x == 14.0f &&
          g_cubeMax.y == 24.0f && g_cubeMax.z == 34.0f);
    CHECK(g_setCoordsCalls == 0);
    // Success without matrix: heading stored in simple transform.
    g_missionCount = 0;
    CHECK(check.AttemptToWarpVehicle(
        reinterpret_cast<CVehicle*>(veh), warpPos, 90.0f));
    CHECK(g_setCoordsCalls == 1 && g_setCoords[0] == 10.0f &&
          g_setCoords[2] == 30.0f);
    CHECK(std::fabs(At<float>(veh, 0x14) - 1.5707964f) < 1e-6f);
    CHECK(g_rotateCalls == 0);
    // Success with matrix: SetRotateZOnly on it.
    At<void*>(veh, 0x18) = g_matrix;
    CHECK(check.AttemptToWarpVehicle(
        reinterpret_cast<CVehicle*>(veh), warpPos, 180.0f));
    CHECK(g_rotateCalls == 1 && g_rotateThis == reinterpret_cast<CMatrix*>(g_matrix));
    CHECK(std::fabs(g_rotateAngle - 3.1415927f) < 1e-6f);

    // Process: stale handle resets the slot.
    ResetGlobals();
    check.Init();
    check.Cars[0].CarID = (1 << 8) | 9; // flag mismatch
    check.Cars[0].bStuck = 1;
    check.Process();
    CHECK(check.Cars[0].CarID == -1 && check.Cars[0].bStuck == 0);

    // Driverless: refresh only, never stuck/warp.
    ResetGlobals();
    check.Init();
    const int32 idle =
        SetupVehicle(0, 3, CVector(1, 2, 3), false);
    check.AddCarToCheck(idle, 100.0f, 0, 1, 1, 0, 0, 5);
    At<CVector>(VehicleSlot(0), 0x08) = CVector(4, 5, 6);
    CTimer::m_snTimeInMilliseconds = 5000;
    check.Process();
    CHECK(check.Cars[0].LastPos.x == 4.0f &&
          check.Cars[0].LastChecked == 5000 &&
          check.Cars[0].bStuck == 0 && g_nthCalls == 0);

    // Stuck timing: strictly greater, unsigned; dist < radius.
    ResetGlobals();
    check.Init();
    const int32 driven =
        SetupVehicle(0, 3, CVector(0, 0, 0), true);
    check.AddCarToCheck(driven, 5.0f, 2000, 0, 0, 0, 0, 0);
    At<CVector>(VehicleSlot(0), 0x08) = CVector(3, 4, 0); // dist 5
    CTimer::m_snTimeInMilliseconds = 3000; // == 1000+2000
    check.Process();
    CHECK(check.Cars[0].LastChecked == 1000); // not yet
    CTimer::m_snTimeInMilliseconds = 3001;
    check.Process();
    CHECK(check.Cars[0].bStuck == 0); // 5 !< 5
    CHECK(check.Cars[0].LastPos.x == 3.0f &&
          check.Cars[0].LastChecked == 3001);
    At<CVector>(VehicleSlot(0), 0x08) = CVector(3, 4, 1);
    CTimer::m_snTimeInMilliseconds = 6000;
    check.Process();
    CHECK(check.Cars[0].bStuck == 1); // dist 1 < 5
    check.Cars[0].StuckRadius =
        std::numeric_limits<float>::quiet_NaN();
    CTimer::m_snTimeInMilliseconds = 9000;
    check.Process();
    CHECK(check.Cars[0].bStuck == 0); // NaN comparison

    // Warp when stuck: bound sphere must be off-camera, then
    // nearest-node attempts until one succeeds.
    ResetGlobals();
    check.Init();
    SetupVehicle(0, 3, CVector(0, 0, 0), true);
    check.AddCarToCheck(driven, 5.0f, 0, 1, 1, 0, 0, 3);
    check.Cars[0].bStuck = 1;
    check.Cars[0].LastChecked = 100000; // no recheck
    g_boundVisible = true;
    check.Process();
    CHECK(g_nthCalls == 0 && g_setCoordsCalls == 0);
    CHECK(g_sphereRadius == 7.0f &&
          g_sphereCentre.x == 100.0f);
    g_boundVisible = false;
    g_warpVisibleLeft = 1; // first attempt target visible
    check.Process();
    CHECK(g_nthCalls == 2 && g_nthSeen[0] == 0 &&
          g_nthSeen[1] == 1);
    CHECK(g_setCoordsCalls == 1 && g_setCoords[0] == 10.0f);
    // Nodes exhausted / not found: no warp.
    ResetGlobals();
    check.Init();
    SetupVehicle(0, 3, CVector(0, 0, 0), true);
    check.AddCarToCheck(driven, 5.0f, 0, 1, 1, 0, 0, 2);
    check.Cars[0].bStuck = 1;
    check.Cars[0].LastChecked = 100000;
    g_nodeFound = false;
    check.Process();
    CHECK(g_nthCalls == 2 && g_setCoordsCalls == 0);
    // NumberOfNodesToCheck == 0: never warps.
    check.Cars[0].NumberOfNodesToCheck = 0;
    g_nodeFound = true;
    check.Process();
    CHECK(g_nthCalls == 2 && g_setCoordsCalls == 0);
    // Negative: one AutoPilot-node attempt, heading from pair.
    check.Cars[0].NumberOfNodesToCheck = -1;
    check.Process();
    CHECK(g_pairFrom == CNodeAddress(1, 2) &&
          g_pairTo == CNodeAddress(3, 4));
    CHECK(g_setCoordsCalls == 1 && g_setCoords[0] == 1.0f);
    CHECK(std::fabs(At<float>(VehicleSlot(0), 0x14) -
                    3.1415927f) < 1e-6f);
    g_pairFound = false;
    check.Process();
    CHECK(g_setCoordsCalls == 1);

    // Upside-down: zz<0 alone, 0<=zz<0.3 needs <4 contact
    // wheels, CanPedStepOutCar gates the warp flag.
    ResetGlobals();
    check.Init();
    SetupVehicle(0, 3, CVector(0, 0, 0), true);
    char* uveh = VehicleSlot(0);
    At<void*>(uveh, 0x18) = g_matrix;
    check.AddCarToCheck(driven, 5.0f, 0, 1, 0, 1, 0, 1);
    check.Cars[0].LastChecked = 100000;
    At<float>(g_matrix, 0x28) = -0.5f;
    At<uint8>(uveh, 0xB94) = 4; // automobile, all wheels down
    g_stepOut = false;
    check.Process();
    CHECK(g_stepOutCalls == 1 && g_setCoordsCalls == 0);
    g_stepOut = true;
    check.Process();
    CHECK(g_setCoordsCalls == 1);
    At<float>(g_matrix, 0x28) = 0.2f; // band: 4 wheels -> no step-out check
    check.Process();
    CHECK(g_stepOutCalls == 2 && g_setCoordsCalls == 1);
    At<uint8>(uveh, 0xB94) = 3;
    check.Process();
    CHECK(g_stepOutCalls == 3 && g_setCoordsCalls == 2);
    At<int32>(uveh, 0x734) = 9; // bike wheels at 0xA08
    At<uint8>(uveh, 0xA08) = 4;
    check.Process();
    CHECK(g_stepOutCalls == 3 && g_setCoordsCalls == 2);
    At<int32>(uveh, 0x734) = 5; // other type: wheels read as 0
    check.Process();
    CHECK(g_stepOutCalls == 4 && g_setCoordsCalls == 3);
    At<float>(g_matrix, 0x28) = std::numeric_limits<float>::quiet_NaN();
    check.Process();
    CHECK(g_stepOutCalls == 4 && g_setCoordsCalls == 3);

    // In-water flag alone can trigger; bWarpCar=0 blocks all.
    ResetGlobals();
    check.Init();
    SetupVehicle(0, 3, CVector(0, 0, 0), true);
    check.AddCarToCheck(driven, 5.0f, 0, 1, 0, 0, 1, 1);
    check.Cars[0].LastChecked = 100000;
    check.Process();
    CHECK(g_setCoordsCalls == 0); // not in water
    At<uint32>(VehicleSlot(0), 0x64) |= 0x100;
    check.Process();
    CHECK(g_setCoordsCalls == 1);
    check.Cars[0].bWarpCar = 0;
    check.Cars[0].bStuck = 1;
    check.Cars[0].bWarpIfStuckFlag = 1;
    check.Process();
    CHECK(g_setCoordsCalls == 1);

    if (failures == 0)
        std::printf("test_stuck_car_check: all passed\n");
    return failures ? 1 : 0;
}
