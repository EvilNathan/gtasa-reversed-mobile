#pragma once

#include "../../core/Types.h"

// CTrafficLights — original in Control/trafficlights.cpp
// (DWARF decl trafficlights.h:22, byte_size 1, all-static).
// All 12 ledger symbols reimplemented in TrafficLights.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11), 0x4323E4..0x433AA4.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Light states (TERAMATI): 0 = green, 1 = amber, 2 = red,
// on a 32768 ms cycle of CTimer::m_snTimeInMilliseconds.
// LightForCars1: green [0,10000), amber [10000,12000),
// red [12000,32768). LightForCars2 is phase-shifted: red
// [0,12000), green [12000,22000), amber [22000,24000),
// red [24000,32768). LightForPeds: 2 on [0,24000), 0 on
// [24000,30768), 1 on [30768,32768). The *_Visual variants
// flash 1/4 (1024 ms toggle) while riots are active; the
// plain variants return 0 (green) under the traffic-lights
// cheat or riots. Return types uint8/int32 are INFERENSI
// (same ABI in w0 either way).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp, Vehicles/CarCtrl.cpp and
//   Vehicles/CarAI.cpp carry local placeholder declarations
//   of this class; this header supersedes them.
// - tests/collision_stubs.cpp weak-stubs ShouldCarStopFor-
//   Light/Bridge, DisplayActualLight and IsMITrafficLight;
//   the strong definitions in TrafficLights.cpp win.

class CEntity;
class CVehicle;

class CTrafficLights {
public:
    static bool ShouldCarStopForLight(CVehicle* vehicle,
                                      bool checkDistance);
    // 0x4323E4; checkDistance name INFERENSI (true = distance
    // test only, false = also require the light to be red/
    // amber for the link's TrafficLightsCycle).
    static uint8 LightForCars1();          // 0x4329CC
    static uint8 LightForCars2();          // 0x432A38
    static uint8 LightForCars1_Visual();   // 0x432ABC
    static uint8 LightForCars2_Visual();   // 0x432B50
    static uint8 LightForPeds();           // 0x432BFC
    static void DisplayActualLight(CEntity* entity); // 0x432C2C
    static int32 FindTrafficLightType(CEntity* entity);
    // 0x433784; 1 for orientation in (60,150) U (240,330)
    // degrees, else 2.
    static bool ShouldCarStopForBridge(CVehicle* vehicle);
    // 0x43384C
    static int32 FindTrafficLightTypeFromOrientation(
        float orientation);                // 0x433910
    static float FindOrientationForTrafficLightType(
        CEntity* entity);                 // 0x43395C
    static bool IsMITrafficLight(int32 modelIndex); // 0x4339E4
};

VALIDATE_SIZE(CTrafficLights, 0x1);
