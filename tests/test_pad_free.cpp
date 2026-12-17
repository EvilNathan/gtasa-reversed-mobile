// Host tests for the Core/Pad.cpp free functions (PadFree,
// reversed, not device-verified). External game systems are
// stubbed below with controllable state, including call
// sequences so the re-call quirks are exercised; no
// libc/libm/std::/new/delete/vtable/typeinfo stubs. Ped /
// vehicle / widget are raw buffers at the TERAMATI offsets.
//
// Build: g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//   tests/test_pad_free.cpp source/game/Core/PadFree.cpp
//   -o /tmp/test_pad_free

#undef NDEBUG
#include "../source/game/Core/PadFree.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- stub state -----------------------------------------------------------
static int stub_pointerButton;
static int stub_pointerArgs[2];
static void* stub_veh;
static bool stub_isDriver;
static void* stub_driverPed;
static void* stub_pedQueue[8];
static int stub_pedQueueLen, stub_pedCalls;
static void* stub_taskResult[0x2C0];
static const void* stub_taskMgrSeen[4];
static int stub_taskCalls;
static int stub_touchQueue[8];
static int stub_touchQueueLen, stub_touchCalls;
static float stub_widgetDist;
static int stub_widgetCalls;

// Globals (asm-labelled storage).
alignas(16) __attribute__((used)) void* g_widgets[256]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
alignas(16) __attribute__((used)) char g_players[0x100]
    asm("_ZN6CWorld7PlayersE");
alignas(16) __attribute__((used)) char g_rsGlobal[0x20] asm("RsGlobal");

template <typename T> static T& at(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// ---- function stubs (signatures mirror PadFree.cpp) -----------------------
int s_PointerGetButton(int a, int b)
    asm("_Z20LIB_PointerGetButtonii");
int s_PointerGetButton(int a, int b) {
    stub_pointerArgs[0] = a;
    stub_pointerArgs[1] = b;
    return stub_pointerButton;
}
void* s_FindPlayerPed(int) asm("_Z13FindPlayerPedi");
void* s_FindPlayerPed(int) {
    int i = stub_pedCalls++;
    return stub_pedQueue[i < stub_pedQueueLen ? i
                                               : stub_pedQueueLen - 1];
}
void* s_FindPlayerVehicle(int, bool) asm("_Z17FindPlayerVehicleib");
void* s_FindPlayerVehicle(int, bool) { return stub_veh; }
bool s_IsDriver(const void*, const void* p)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool s_IsDriver(const void*, const void* p) {
    stub_driverPed = const_cast<void*>(p);
    return stub_isDriver;
}
void* s_FindActiveTask(const void* tm, int type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* s_FindActiveTask(const void* tm, int type) {
    if (stub_taskCalls < 4)
        stub_taskMgrSeen[stub_taskCalls] = tm;
    stub_taskCalls++;
    return stub_taskResult[type & 0x2FF];
}
int s_GetNumTouches() asm("_ZN15CTouchInterface13GetNumTouchesEv");
int s_GetNumTouches() {
    int i = stub_touchCalls++;
    return stub_touchQueue[i < stub_touchQueueLen
                                ? i
                                : stub_touchQueueLen - 1];
}

static float widgetDist(void*) {
    stub_widgetCalls++;
    return stub_widgetDist;
}

static void resetStubs() {
    stub_pointerButton = 0;
    stub_veh = nullptr;
    stub_isDriver = false;
    stub_driverPed = nullptr;
    stub_pedQueueLen = 1;
    stub_pedQueue[0] = nullptr;
    stub_pedCalls = 0;
    std::memset(stub_taskResult, 0, sizeof(stub_taskResult));
    stub_taskCalls = 0;
    stub_touchQueueLen = 1;
    stub_touchQueue[0] = 0;
    stub_touchCalls = 0;
    stub_widgetDist = 0;
    stub_widgetCalls = 0;
    std::memset(g_widgets, 0, sizeof(g_widgets));
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_rsGlobal, 0, sizeof(g_rsGlobal));
    at<int>(g_rsGlobal, 8) = 1000; // threshold = 5.0f
}

int main() {
    alignas(16) static char ped[0x800];
    alignas(16) static char ped2[0x800];
    alignas(16) static char veh[0x800];
    alignas(16) static char intel[0x40];
    alignas(16) static char widget[0x40];
    static void* vtable[8];
    vtable[6] = reinterpret_cast<void*>(&widgetDist);
    at<void*>(widget, 0) = vtable;
    auto setupPedVeh = [&]() {
        std::memset(ped, 0, sizeof(ped));
        std::memset(ped2, 0, sizeof(ped2));
        std::memset(veh, 0, sizeof(veh));
        at<void*>(ped, 0x708) = veh;
        at<void*>(ped, 0x538) = intel;
        at<void*>(ped2, 0x538) = intel;
        stub_veh = veh;
        stub_pedQueue[0] = ped;
        stub_pedQueueLen = 1;
    };

    // IsPointerDown: (state | 1) == 3, args pass through.
    resetStubs();
    for (int state = -2; state <= 5; state++) {
        stub_pointerButton = state;
        CHECK(IsPointerDown(7, 9) == (state == 2 || state == 3));
    }
    CHECK(stub_pointerArgs[0] == 7 && stub_pointerArgs[1] == 9);

    // DisableHorn: no vehicle -> false, ped never asked.
    resetStubs();
    CHECK(!DisableHorn());
    CHECK(stub_pedCalls == 0);

    // Vehicle types 3/4/5/6 disable, gated on ped vehicle ptr.
    for (int type = -1; type <= 8; type++) {
        resetStubs();
        setupPedVeh();
        at<int>(veh, 0x738) = type;
        stub_isDriver = true; // would make the tail false
        bool expect = type >= 3 && type <= 6;
        CHECK(DisableHorn() == expect);
    }
    // Ped vehicle null: type check skipped entirely.
    resetStubs();
    setupPedVeh();
    at<void*>(ped, 0x708) = nullptr;
    at<int>(veh, 0x738) = 5;
    stub_isDriver = true;
    CHECK(!DisableHorn());
    // Remote vehicle (Players+0xE0) disables regardless.
    at<void*>(g_players, 0xE0) = veh;
    CHECK(DisableHorn());
    // Tail: !IsDriver, with a fresh FindPlayerPed result.
    resetStubs();
    setupPedVeh();
    at<void*>(ped, 0x708) = nullptr;
    stub_pedQueue[0] = ped;
    stub_pedQueue[1] = ped2;
    stub_pedQueueLen = 2;
    stub_isDriver = false;
    CHECK(DisableHorn());
    CHECK(stub_driverPed == ped2);
    CHECK(stub_pedCalls == 2);

    // PlayerIsEnteringCar: null ped -> false, no task query.
    resetStubs();
    CHECK(!PlayerIsEnteringCar());
    CHECK(stub_taskCalls == 0);
    // Task 0x2BD active; manager is intel+8 (embedded).
    resetStubs();
    setupPedVeh();
    stub_taskResult[0x2BD] = ped;
    CHECK(PlayerIsEnteringCar());
    CHECK(stub_taskMgrSeen[0] == intel + 8);
    CHECK(stub_pedCalls == 2); // null check + re-call
    // Only 0x2BC active: both queried, ped re-called thrice.
    resetStubs();
    setupPedVeh();
    stub_taskResult[0x2BC] = ped;
    CHECK(PlayerIsEnteringCar());
    CHECK(stub_taskCalls == 2);
    CHECK(stub_taskMgrSeen[1] == intel + 8);
    CHECK(stub_pedCalls == 3);
    // Neither active.
    resetStubs();
    setupPedVeh();
    CHECK(!PlayerIsEnteringCar());

    // IsPinchZooming: missing widget -> false, touches unread.
    resetStubs();
    CHECK(!IsPinchZooming(true));
    CHECK(stub_touchCalls == 0);
    // <= 1 touch -> false (standalone quirk), flag cleared:
    // prove clearing by a following first-frame result below.
    g_widgets[175] = widget;
    stub_touchQueue[0] = 1;
    CHECK(!IsPinchZooming(false));
    CHECK(stub_widgetCalls == 0);
    // Second GetNumTouches() dropping below 2 -> false.
    stub_touchQueue[0] = 2;
    stub_touchQueue[1] = 1;
    stub_touchQueueLen = 2;
    stub_touchCalls = 0;
    CHECK(!IsPinchZooming(false));
    CHECK(stub_widgetCalls == 0);
    // First zooming frame: delta 0 -> false both directions.
    resetStubs();
    g_widgets[175] = widget;
    stub_touchQueue[0] = 2;
    stub_widgetDist = 100;
    CHECK(!IsPinchZooming(false));
    CHECK(!IsPinchZooming(true));
    // Fingers close: delta = 100-90 = 10 > 5 -> zoom-out true,
    // last advances to 90; same distance again -> false.
    stub_widgetDist = 90;
    CHECK(IsPinchZooming(false));
    CHECK(!IsPinchZooming(false));
    // Exactly at threshold (90-85 = 5): strict, false, and
    // last does not advance, so 84 then gives delta 6 -> true.
    stub_widgetDist = 85;
    CHECK(!IsPinchZooming(false));
    stub_widgetDist = 84;
    CHECK(IsPinchZooming(false));
    // Fingers spread: delta = 84-95 = -11 < -5 -> zoom-in true.
    stub_widgetDist = 95;
    CHECK(IsPinchZooming(true));
    CHECK(!IsPinchZooming(false));
    // <= 1 touch clears the flag: next 2-touch frame is a
    // first frame again (delta 0) even far from last distance.
    stub_touchQueue[0] = 1;
    CHECK(!IsPinchZooming(false));
    stub_touchQueue[0] = 2;
    stub_widgetDist = 10;
    CHECK(!IsPinchZooming(false));

    // LittleTest / global array dtor: callable, no observable
    // state (counter is function-local in the original too).
    LittleTest();
    LittleTest();
    PadFreeGlobalArrayDtor();

    if (failures == 0)
        std::printf("test_pad_free: all checks passed\n");
    return failures ? 1 : 0;
}
