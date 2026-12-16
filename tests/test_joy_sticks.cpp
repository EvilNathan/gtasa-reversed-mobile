// Host tests for CJoySticks (reversed, not device-verified).
// No external dependencies, so no stubs are needed.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/JoySticks.h"

#include <cstdio>
#include <cstring>
#include <new>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static void Poison(JoyStruct& j) {
    std::memset(&j, 0xA5, sizeof(j));
}

// Cleared fields are zero; vendor/product/padding survive.
static void CheckCleared(const JoyStruct& j) {
    CHECK(j.wDeviceID == 0);
    CHECK(!j.bJoyAttachedToPort);
    CHECK(!j.bZAxisPresent);
    CHECK(!j.bZRotPresent);
    CHECK(j.wVendorID == 0xA5A5A5A5u);
    CHECK(j.wProductID == 0xA5A5A5A5u);
    CHECK(reinterpret_cast<const unsigned char*>(&j)[7] == 0xA5);
}

int main() {
    // Ctor over poisoned memory: both entries cleared, quirks kept.
    alignas(CJoySticks) unsigned char buf[sizeof(CJoySticks)];
    std::memset(buf, 0xA5, sizeof(buf));
    CJoySticks* sticks = new (buf) CJoySticks();
    CheckCleared(sticks->JoyStickNum[0]);
    CheckCleared(sticks->JoyStickNum[1]);

    // ClearJoyInfo(1) touches entry 1 only.
    Poison(sticks->JoyStickNum[0]);
    Poison(sticks->JoyStickNum[1]);
    sticks->ClearJoyInfo(1);
    CHECK(sticks->JoyStickNum[0].wDeviceID == 0xA5A5A5A5u);
    CHECK(reinterpret_cast<const unsigned char*>(
              &sticks->JoyStickNum[0])[4] == 0xA5);
    CheckCleared(sticks->JoyStickNum[1]);

    // ClearJoyInfo(0) likewise.
    Poison(sticks->JoyStickNum[0]);
    Poison(sticks->JoyStickNum[1]);
    sticks->ClearJoyInfo(0);
    CheckCleared(sticks->JoyStickNum[0]);
    CHECK(sticks->JoyStickNum[1].wDeviceID == 0xA5A5A5A5u);

    // Quirk: no bounds check. Index 2 and -1 write the
    // JoyStruct-sized slots just past / before the object
    // (kept inside one backing buffer here).
    alignas(CJoySticks) static unsigned char wide[0x60];
    std::memset(wide, 0xA5, sizeof(wide));
    CJoySticks* mid = reinterpret_cast<CJoySticks*>(wide + 0x20);
    mid->ClearJoyInfo(2);
    CheckCleared(*reinterpret_cast<JoyStruct*>(wide + 0x40));
    mid->ClearJoyInfo(-1);
    CheckCleared(*reinterpret_cast<JoyStruct*>(wide + 0x10));
    // The object itself was not touched by either call.
    CHECK(mid->JoyStickNum[0].wDeviceID == 0xA5A5A5A5u);
    CHECK(mid->JoyStickNum[1].wDeviceID == 0xA5A5A5A5u);

    if (failures == 0)
        std::printf("test_joy_sticks: all checks passed\n");
    return failures != 0;
}
