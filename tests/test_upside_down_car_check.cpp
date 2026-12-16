// Host tests for CUpsideDownCarCheck (reversed, NOT verified
// on device). Externals stubbed here; both are already
// reversed in other repo files (Pools.cpp, Timer.cpp), so
// their stubs are weak, attribute in front of the definition.
#include "../source/game/Control/UpsideDownCarCheck.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Core/Timer.h"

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

WEAK float CTimer::ms_fTimeStep;
WEAK CVehiclePool* CPools::ms_pVehiclePool;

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
alignas(16) static char g_matrix[0x40];

template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

static char* VehicleSlot(int index) {
    return g_poolStorage + index * 0xC68;
}

// Fresh vehicle in pool slot `index`, handle (index<<8)|flag.
static int32 SetupVehicle(int index, uint8 flag, int32 type,
                          uint8 wheels, float zz) {
    char* veh = VehicleSlot(index);
    std::memset(veh, 0, 0xC68);
    At<void**>(veh, 0) = g_vtable;
    At<void*>(veh, 0x18) = g_matrix; // m_pMat
    At<int32>(veh, 0x734) = type;
    At<uint8>(veh, type == 9 ? 0xA08 : 0xB94) = wheels;
    At<float>(g_matrix, 0x28) = zz;
    g_poolFlags[index] = flag;
    return (index << 8) | flag;
}

static void ResetGlobals() {
    g_stepOutCalls = 0;
    g_stepOut = true;
    CTimer::ms_fTimeStep = 1.0f; // delta = 20 ms
    std::memset(g_poolStorage, 0, sizeof(g_poolStorage));
    std::memset(g_poolFlags, 0x80, sizeof(g_poolFlags));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    g_pool.m_aStorage =
        reinterpret_cast<CPlane*>(g_poolStorage);
    g_pool.m_aFlags = g_poolFlags;
    CPools::ms_pVehiclePool = &g_pool;
}

int main() {
    for (auto& slot : g_vtable)
        slot = nullptr;
    g_vtable[58] = reinterpret_cast<void*>(&CanPedStepOutCarStub);

    CUpsideDownCarCheck check;
    // Init: every slot {-1, 0}.
    std::memset(&check, 0xAA, sizeof(check));
    check.Init();
    for (auto& data : check.Cars)
        CHECK(data.CarID == -1 && data.UpsideDownTimer == 0);
    CHECK(check.AreAnyCarsUpsideDown() == 0);
    CHECK(check.HasCarBeenUpsideDownForAWhile(-1) == 0);

    // Add: first empty slot, duplicates allowed, full = no-op,
    // negative id leaves the slot empty for the next add.
    check.AddCarToCheck(-5);
    CHECK(check.Cars[0].CarID == -5);
    check.AddCarToCheck(100);
    CHECK(check.Cars[0].CarID == 100); // overwrote negative
    check.AddCarToCheck(100);          // duplicate
    CHECK(check.Cars[1].CarID == 100);
    for (int i = 2; i < 6; ++i)
        check.AddCarToCheck(200 + i);
    check.AddCarToCheck(999); // full
    for (auto& data : check.Cars)
        CHECK(data.CarID != 999);

    // Has: first match only, strict > 2000 unsigned.
    check.Cars[0].UpsideDownTimer = 2000;
    check.Cars[1].UpsideDownTimer = 5000;
    CHECK(check.HasCarBeenUpsideDownForAWhile(100) == 0);
    check.Cars[0].UpsideDownTimer = 2001;
    CHECK(check.HasCarBeenUpsideDownForAWhile(100) == 1);
    CHECK(check.HasCarBeenUpsideDownForAWhile(12345) == 0);
    // AreAny: needs CarID >= 0.
    CHECK(check.AreAnyCarsUpsideDown() == 1);
    check.Cars[0].CarID = -1;
    check.Cars[1].CarID = -1;
    CHECK(check.AreAnyCarsUpsideDown() == 0); // timers ignored
    // Remove: every match, timer cleared; -1 clears empties.
    check.Init();
    check.AddCarToCheck(100);
    check.AddCarToCheck(100);
    check.Cars[0].UpsideDownTimer = 7;
    check.Cars[1].UpsideDownTimer = 9;
    check.RemoveCarFromCheck(100);
    CHECK(check.Cars[0].CarID == -1 &&
          check.Cars[0].UpsideDownTimer == 0);
    CHECK(check.Cars[1].CarID == -1 &&
          check.Cars[1].UpsideDownTimer == 0);
    check.Cars[2].UpsideDownTimer = 42; // empty slot, stale timer
    // -1 matches the first empty slot (timer 0), not Cars[2].
    CHECK(check.HasCarBeenUpsideDownForAWhile(-1) == 0);
    check.RemoveCarFromCheck(-1);
    CHECK(check.Cars[2].UpsideDownTimer == 0);

    // IsCarUpsideDown(const CVehicle*): zz bands, wheels, type,
    // CanPedStepOutCar gate, NaN.
    ResetGlobals();
    int32 car = SetupVehicle(0, 3, 0, 4, -0.5f); // auto, zz<0
    const CVehicle* veh =
        reinterpret_cast<const CVehicle*>(VehicleSlot(0));
    CHECK(check.IsCarUpsideDown(veh) == 1); // wheels irrelevant
    CHECK(g_stepOutCalls == 1);
    g_stepOut = false;
    CHECK(check.IsCarUpsideDown(veh) == 0);
    g_stepOut = true;
    At<float>(g_matrix, 0x28) = 0.2f; // band, 4 wheels down
    CHECK(check.IsCarUpsideDown(veh) == 0);
    CHECK(g_stepOutCalls == 2); // gate not reached
    At<uint8>(VehicleSlot(0), 0xB94) = 3;
    CHECK(check.IsCarUpsideDown(veh) == 1);
    At<float>(g_matrix, 0x28) = 0.3f; // not < 0.3
    CHECK(check.IsCarUpsideDown(veh) == 0);
    At<float>(g_matrix, 0x28) =
        std::numeric_limits<float>::quiet_NaN();
    CHECK(check.IsCarUpsideDown(veh) == 0);
    SetupVehicle(0, 3, 9, 4, 0.2f); // bike wheels at 0xA08
    CHECK(check.IsCarUpsideDown(veh) == 0);
    At<uint8>(VehicleSlot(0), 0xA08) = 2;
    CHECK(check.IsCarUpsideDown(veh) == 1);
    SetupVehicle(0, 3, 5, 0, 0.2f); // other type: wheels = 0
    CHECK(check.IsCarUpsideDown(veh) == 1);

    // IsCarUpsideDown(int): no flag validation — a stale
    // handle still reads the slot's current vehicle.
    ResetGlobals();
    car = SetupVehicle(1, 7, 0, 0, -1.0f);
    CHECK(check.IsCarUpsideDown(car) == 1);
    CHECK(check.IsCarUpsideDown(car ^ 1) == 1); // flag mismatch
    At<float>(g_matrix, 0x28) = 1.0f;
    CHECK(check.IsCarUpsideDown(car) == 0);

    // UpdateTimers: accumulate while upside down, reset
    // otherwise; invalid/empty slots reset to {-1, 0}.
    ResetGlobals();
    check.Init();
    car = SetupVehicle(0, 3, 0, 0, -1.0f);
    check.AddCarToCheck(car);
    check.Cars[1].CarID = (1 << 8) | 9; // flag mismatch
    check.Cars[1].UpsideDownTimer = 500;
    check.Cars[2].CarID = -7; // negative, not -1
    check.Cars[2].UpsideDownTimer = 500;
    check.Cars[3].UpsideDownTimer = 500; // empty
    check.UpdateTimers();                // delta 20
    CHECK(check.Cars[0].CarID == car &&
          check.Cars[0].UpsideDownTimer == 20);
    CHECK(check.Cars[1].CarID == -1 &&
          check.Cars[1].UpsideDownTimer == 0);
    CHECK(check.Cars[2].CarID == -1 &&
          check.Cars[2].UpsideDownTimer == 0);
    CHECK(check.Cars[3].UpsideDownTimer == 0);
    CTimer::ms_fTimeStep = 2.5f; // delta 50
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 70);
    At<float>(g_matrix, 0x28) = 1.0f; // right side up
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 0);
    At<float>(g_matrix, 0x28) = -1.0f;
    g_stepOut = false; // gate refuses: timer stays reset
    check.Cars[0].UpsideDownTimer = 123;
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 0);
    g_stepOut = true;
    // fcvtzu edges: negative/NaN timestep adds 0, huge
    // saturates instead of wrapping.
    CTimer::ms_fTimeStep = -1.0f;
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 0);
    CTimer::ms_fTimeStep =
        std::numeric_limits<float>::quiet_NaN();
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 0);
    CTimer::ms_fTimeStep = 1e30f;
    check.UpdateTimers();
    CHECK(check.Cars[0].UpsideDownTimer == 0xFFFFFFFFu);
    CHECK(check.AreAnyCarsUpsideDown() == 1);
    CHECK(check.HasCarBeenUpsideDownForAWhile(car) == 1);

    if (failures == 0)
        std::printf("test_upside_down_car_check: all passed\n");
    return failures ? 1 : 0;
}
