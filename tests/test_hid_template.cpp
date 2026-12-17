// Host tests for HIDTemplate.cpp (Menu_SwitchOffToGame,
// FindPlayerPed, FindPlayerCentreOfWorldForMap). Externals
// already reversed elsewhere (CHID statics in HID.cpp, CPad
// in Pad.cpp, CTimer in Timer.cpp) are weak here so the real
// TUs win when linked into gtarev; the asm-labelled globals
// are defined with their original symbol names. No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_hid_template.cpp
//       source/game/HUD/HIDTemplate.cpp
//       -o /tmp/test_hid_template
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/HUD/HIDTemplate.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Placeable.h"
#include "../source/game/Core/PlayerInfo.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- call-order callLog ---------------------------------------------
static std::string callLog;

// --- weak stubs: already reversed in HID.cpp/Pad.cpp/Timer.cpp --
__attribute__((weak)) CHID* CHID::m_pInstance[4];
__attribute__((weak)) int32 CHID::m_nDeadFrames;
__attribute__((weak)) int32 CHID::currentInstanceIndex;

static CPad pads[2];
__attribute__((weak)) CPad* CPad::GetPad(int32 pad) {
    callLog += pad == 0 ? '0' : '1';
    return &pads[pad];
}
__attribute__((weak)) void CPad::Clear(bool a, bool b) {
    callLog += 'C';
    CHECK(this == &pads[0]);
    CHECK(!a && b);
}
__attribute__((weak)) void CPad::ClearKeyBoardHistory() { callLog += 'K'; }
__attribute__((weak)) void CPad::ClearMouseHistory() { callLog += 'M'; }
__attribute__((weak)) void CTimer::EndUserPause() { callLog += 'P'; }
__attribute__((weak)) void CTimer::Update() { callLog += 'U'; }
__attribute__((weak)) CPlayerInfo::CPlayerInfo() {}

// --- asm-labelled externals owned elsewhere -----------------------
void StubCreateAll() asm("_ZN15CTouchInterface9CreateAllEv");
void StubCreateAll() { callLog += 'W'; }
void StubSaveTelemetry() asm("_Z13SaveTelemetryv");
void StubSaveTelemetry() { callLog += 'S'; }
static int outsideCalls = 0;
void StubOutside(CVector& pos)
    asm("_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector");
void StubOutside(CVector& pos) {
    ++outsideCalls;
    pos.x += 100.0f; // prove the in-place adjustment is applied
}
uint16 stubOldDisable asm("_ZL24oldDisablePlayerControls");
extern char stubSettings[] asm("_ZN14MobileSettings8settingsE");
char stubSettings[0x28 * 37];
float stubLodScale asm("_ZN9CRenderer15ms_lodDistScaleE");
CPlayerInfo stubPlayers[2] asm("_ZN6CWorld7PlayersE");
uint8 stubPlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
uint8 stubCarsAroundCamera
    asm("_ZN8CCarCtrl26bCarsGeneratedAroundCameraE");
extern uint8 stubCamera[] asm("TheCamera");
uint8 stubCamera[0xDB0];

// --- fake entities: raw CPlaceable/CPed-shaped storage ----------
alignas(16) static uint8 pedRaw[2][0x800];
alignas(16) static uint8 vehicleRaw[0x800];
alignas(16) static uint8 matrixRaw[0x50];

static void SetPos(uint8* entity, float x, float y, float z) {
    CVector pos(x, y, z);
    std::memcpy(entity + 0x08, &pos, sizeof(pos)); // m_transform
    void* nullMat = nullptr;
    std::memcpy(entity + 0x18, &nullMat, sizeof(nullMat)); // m_pMat
}
static bool Near(const CVector& v, float x, float y, float z) {
    return std::fabs(v.x - x) < 0.001f && std::fabs(v.y - y) < 0.001f &&
           std::fabs(v.z - z) < 0.001f;
}

int main() {
    CHECK(sizeof(CVector) == 0xC);
    CHECK(sizeof(CHID) == 0x8);
    CHECK(sizeof(CPlayerInfo) == 0x1D8);
    CHECK(sizeof(CPad) == 0x158);

    // --- Menu_SwitchOffToGame -----------------------------------
    std::memset(pads, 0, sizeof(pads));
    std::memset(stubSettings, 0, sizeof(stubSettings));
    CHID::m_pInstance[0] = nullptr;
    CHID::m_nDeadFrames = 7;
    stubOldDisable = 0x1234;
    *reinterpret_cast<int32*>(stubSettings + 0x60) = 40; // draw dist
    pads[0].LastTimeTouched = 99;
    pads[1].LastTimeTouched = 88;
    pads[1].JustOutOfFrontEnd = 0;
    pads[1].DisablePlayerControls = 0x7777;

    callLog.clear();
    Menu_SwitchOffToGame();
    // No instance: dead frames untouched. CreateAll once, then
    // GetPad(0) before each pad call, GetPad(1) only for its
    // LastTimeTouched reset.
    CHECK(CHID::m_nDeadFrames == 7);
    CHECK(callLog == "W0C0K0MPUS0010");
    CHECK(pads[0].JustOutOfFrontEnd == 1);
    CHECK(pads[0].LastTimeTouched == 0);
    CHECK(pads[1].LastTimeTouched == 0);
    CHECK(pads[1].JustOutOfFrontEnd == 0);       // pad 1 untouched
    CHECK(pads[1].DisablePlayerControls == 0x7777);
    CHECK(pads[0].DisablePlayerControls == 0x1234);
    CHECK(std::fabs(stubLodScale - 1.225f) < 0.0001f); // .875+40*.875*.01

    // Second call: bInitWidgets latched (no 'W'), dead frames
    // now set because m_pInstance[0] is non-null.
    CHID::m_pInstance[0] = reinterpret_cast<CHID*>(pedRaw[0]);
    *reinterpret_cast<int32*>(stubSettings + 0x60) = 0;
    callLog.clear();
    Menu_SwitchOffToGame();
    CHECK(CHID::m_nDeadFrames == 1);
    CHECK(callLog.find('W') == std::string::npos);
    CHECK(std::fabs(stubLodScale - 0.875f) < 0.0001f);

    // --- FindPlayerPed ------------------------------------------
    std::memset(static_cast<void*>(stubPlayers), 0, sizeof(stubPlayers));
    stubPlayers[0].pPed = reinterpret_cast<CPlayerPed*>(pedRaw[0]);
    stubPlayers[1].pPed = reinterpret_cast<CPlayerPed*>(pedRaw[1]);
    stubPlayerInFocus = 1;
    CHID::currentInstanceIndex = 0;
    CHECK(FindPlayerPed(0) == reinterpret_cast<CPed*>(pedRaw[0]));
    CHECK(FindPlayerPed(1) == reinterpret_cast<CPed*>(pedRaw[1]));
    CHECK(FindPlayerPed(-1) == reinterpret_cast<CPed*>(pedRaw[1]));
    stubPlayerInFocus = 0;
    CHECK(FindPlayerPed(-5) == reinterpret_cast<CPed*>(pedRaw[0]));
    // Instance 1 forces slot 1, argument ignored.
    CHID::currentInstanceIndex = 1;
    CHECK(FindPlayerPed(0) == reinterpret_cast<CPed*>(pedRaw[1]));
    CHECK(FindPlayerPed(-1) == reinterpret_cast<CPed*>(pedRaw[1]));
    CHID::currentInstanceIndex = 0;

    // --- FindPlayerCentreOfWorldForMap --------------------------
    std::memset(pedRaw, 0, sizeof(pedRaw));
    std::memset(vehicleRaw, 0, sizeof(vehicleRaw));
    std::memset(stubCamera, 0, sizeof(stubCamera));
    SetPos(pedRaw[0], 1.0f, 2.0f, 3.0f);
    SetPos(pedRaw[1], 10.0f, 20.0f, 30.0f);
    SetPos(vehicleRaw, 50.0f, 60.0f, 70.0f);
    SetPos(stubCamera, 7.0f, 8.0f, 9.0f);
    stubPlayerInFocus = 0;
    stubCarsAroundCamera = 0;
    stubPlayers[0].pRemoteVehicle = nullptr;
    stubPlayers[1].pRemoteVehicle = nullptr;

    // Plain ped position (+100 x from the outside-world stub).
    outsideCalls = 0;
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 101.0f, 2.0f, 3.0f));
    CHECK(outsideCalls == 1);
    CHECK(Near(FindPlayerCentreOfWorldForMap(-1), 101.0f, 2.0f, 3.0f));

    // Matrix translation wins over the simple transform.
    std::memset(matrixRaw, 0, sizeof(matrixRaw));
    CVector matPos(4.0f, 5.0f, 6.0f);
    std::memcpy(matrixRaw + 0x30, &matPos, sizeof(matPos));
    void* matPtr = matrixRaw;
    std::memcpy(pedRaw[0] + 0x18, &matPtr, sizeof(matPtr));
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 104.0f, 5.0f, 6.0f));
    void* nullMat = nullptr;
    std::memcpy(pedRaw[0] + 0x18, &nullMat, sizeof(nullMat));

    // Null slot ped: zero vector, no outside-world call.
    stubPlayers[1].pPed = nullptr;
    outsideCalls = 0;
    CHECK(Near(FindPlayerCentreOfWorldForMap(1), 0.0f, 0.0f, 0.0f));
    CHECK(outsideCalls == 0);
    stubPlayers[1].pPed = reinterpret_cast<CPlayerPed*>(pedRaw[1]);

    // Camera branch beats everything.
    stubCarsAroundCamera = 1;
    stubPlayers[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(vehicleRaw);
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 107.0f, 8.0f, 9.0f));
    stubCarsAroundCamera = 0;

    // Remote vehicle next.
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 150.0f, 60.0f, 70.0f));
    stubPlayers[0].pRemoteVehicle = nullptr;

    // Focus ped in a vehicle: vehicle position. Flag byte
    // +0x585 bit 0, m_pMyVehicle +0x708.
    pedRaw[0][0x585] = 0x01;
    void* vehPtr = vehicleRaw;
    std::memcpy(pedRaw[0] + 0x708, &vehPtr, sizeof(vehPtr));
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 150.0f, 60.0f, 70.0f));
    // Flag clear: back to the ped itself.
    pedRaw[0][0x585] = 0x00;
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 101.0f, 2.0f, 3.0f));
    // Flag set but no vehicle pointer: ped itself.
    pedRaw[0][0x585] = 0x01;
    std::memcpy(pedRaw[0] + 0x708, &nullMat, sizeof(nullMat));
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 101.0f, 2.0f, 3.0f));
    pedRaw[0][0x585] = 0x00;

    // Asymmetry: instance 1 forces the existence check to
    // slot 1, but the remote-vehicle lookup still uses the
    // argument slot 0.
    CHID::currentInstanceIndex = 1;
    stubPlayers[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(vehicleRaw);
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 150.0f, 60.0f, 70.0f));
    stubPlayers[0].pRemoteVehicle = nullptr;
    // ... and with no remote vehicle, Players[0].pPed is used,
    // not Players[1].pPed.
    CHECK(Near(FindPlayerCentreOfWorldForMap(0), 101.0f, 2.0f, 3.0f));
    CHID::currentInstanceIndex = 0;

    if (failures == 0)
        std::printf("test_hid_template: all checks passed\n");
    return failures ? 1 : 0;
}
