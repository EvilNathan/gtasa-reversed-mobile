// PadFree — see PadFree.h for scope/status. Bodies follow the
// arm64 disassembly of the locked target build function by
// function; addresses in comments are the original entry
// points. Status: reversed, NOT verified.
#include "PadFree.h"

namespace {

// Raw access, same idiom as Pad.cpp; offsets TERAMATI in the
// standalone bodies below, field meanings INFERENSI.
template <typename T> T at(const void* p, int off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

} // namespace

// File-scope statics of IsPinchZooming (TERAMATI symbols
// _ZL8bZooming 0xBC2CE4, _ZL13fLastDistance 0xBC2CE8); plain
// static so the mangled names match the originals.
static uint8 bZooming;
static float fLastDistance;

namespace padfreeext { // external symbols, original mangled names
int PointerGetButton(int a, int b)
    asm("_Z20LIB_PointerGetButtonii"); // 0x32703C
CPed* FindPlayerPed(int id) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
CVehicle* FindPlayerVehicle(int id, bool b)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
bool VehicleIsDriver(const CVehicle* v, const CPed* p)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed"); // 0x6A8868
void* TaskManagerFindActiveTaskByType(const void* tm, int type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348
int GetNumTouches()
    asm("_ZN15CTouchInterface13GetNumTouchesEv"); // 0x36F9DC
extern void* g_widgets[]
    asm("_ZN15CTouchInterface10m_pWidgetsE"); // 0x8D2010
extern char g_players[] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
extern char g_rsGlobal[] asm("RsGlobal"); // width +8 (Pad.cpp)
} // namespace padfreeext
using namespace padfreeext;

// 0x234F80: bare ret (TERAMATI).
extern "C" void PadFreeGlobalArrayDtor() {}

// 0x4DAD40: arguments pass through unchanged; (state | 1) == 3.
bool IsPointerDown(uint32 a, uint32 b) {
    return (PointerGetButton(static_cast<int>(a),
                             static_cast<int>(b)) |
            1) == 3;
}

// 0x4DD204. Quirks vs the inlined copy in Pad.cpp: the type
// tested is the player vehicle's (+0x738 on the
// FindPlayerVehicle result), gated only on the ped's vehicle
// pointer (+0x708) being non-null; the ped is dereferenced
// unchecked, and FindPlayerPed(-1) is called again for the
// IsDriver argument instead of reusing the first result.
// Type set TERAMATI as mask 0x58 (bits 3/4/6, unsigned <= 6)
// plus a separate == 5 test.
bool DisableHorn() {
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (!veh)
        return false;
    if (at<void*>(FindPlayerPed(-1), 0x708)) {
        int type = at<int>(veh, 0x738);
        if (type == 3 || type == 4 || type == 5 || type == 6)
            return true;
    }
    if (at<void*>(g_players, 0xE0))
        return true;
    return !VehicleIsDriver(veh, FindPlayerPed(-1));
}

// 0x4DD96C. Quirks vs the inlined copy in Pad.cpp:
// FindPlayerPed(-1) is re-called (unchecked) for each task
// type, and the task manager is the object embedded at
// intelligence + 8 (`add x0, x8, #8`, TERAMATI), not a
// pointer loaded from +8.
bool PlayerIsEnteringCar() {
    if (!FindPlayerPed(-1))
        return false;
    if (TaskManagerFindActiveTaskByType(
            static_cast<const char*>(
                at<void*>(FindPlayerPed(-1), 0x538)) +
                8,
            0x2BD))
        return true;
    return TaskManagerFindActiveTaskByType(
               static_cast<const char*>(
                   at<void*>(FindPlayerPed(-1), 0x538)) +
                   8,
               0x2BC) != nullptr;
}

// 0x4DF468. Quirks vs the inlined copy in Pad.cpp: <= 1 touch
// returns false (the inlined copy returns true), and
// GetNumTouches() is called twice, the second < 2 check
// returning false without clearing bZooming. bZooming is
// compared == 1, not != 0. Threshold constant 0.005f
// TERAMATI at 0x73E788 (bits 0x3BA3D70A); the width is
// negated as an int before conversion when zoomIn. Equality
// with the threshold is false in both directions (strict
// < / >), and fLastDistance advances only on true or on the
// first zooming frame.
bool IsPinchZooming(bool zoomIn) {
    void* widget = g_widgets[175]; // +0x578 (TERAMATI)
    if (!widget)
        return false;
    if (GetNumTouches() <= 1) {
        bZooming = 0;
        return false;
    }
    if (GetNumTouches() < 2)
        return false;
    using Fn = float (*)(void*);
    float dist = reinterpret_cast<Fn>(at<void**>(widget, 0)[6])(
        widget); // vtable +0x30
    float prev = dist;
    if (bZooming == 1)
        prev = fLastDistance;
    else {
        bZooming = 1;
        fLastDistance = dist;
    }
    float delta = prev - dist;
    int width = at<int>(g_rsGlobal, 8);
    float thresh =
        static_cast<float>(zoomIn ? -width : width) * 0.005f;
    if (zoomIn ? delta < thresh : delta > thresh) {
        fLastDistance = dist;
        return true;
    }
    return false;
}

// 0x4E0224: counter name TERAMATI from its symbol
// (_ZZ10LittleTestvE4Cunt); kept so the symbol matches.
void LittleTest() {
    [[maybe_unused]] static int Cunt;
    Cunt++;
}
