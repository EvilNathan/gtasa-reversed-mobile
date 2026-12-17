// Host tests for EventFree2 (reversed, not
// device-verified). PadHandler is static (_ZL...) in the
// original TU, so this test includes the .cpp to reach it —
// do NOT also link EventFree2.cpp into the test executable.
// Already-reversed externals (RsInputDeviceAttach,
// CPad::GetPad, ControlsManager + its UpdateJoy* methods,
// CPad::m_bMapPadOneToPadTwo) get weak stubs/definitions
// that record calls; the strong definitions win when
// integrated. No libc/libm/std::/vtable/typeinfo stubs and
// no vptr is ever asserted (ControlsManager has none).

#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/EventFree2.h"

// ---- weak stubs: reversed externals, call log in order ----
static char callLog[64];
static void Log(char c) {
    std::size_t n = std::strlen(callLog);
    callLog[n] = c;
    callLog[n + 1] = '\0';
}

static int32 attachCalls;
static RsInputDeviceType seenAttachType;
static RsEventStatus (*seenAttachHandler)(RsEvent, void*);
static int32 attachResult;
__attribute__((weak)) int32 RsInputDeviceAttach(
    RsInputDeviceType type,
    RsEventStatus (*handler)(RsEvent, void*)) {
    attachCalls++;
    seenAttachType = type;
    seenAttachHandler = handler;
    Log('A');
    return attachResult;
}

static int32 getPadCalls;
static int32 seenGetPad;
__attribute__((weak)) CPad* CPad::GetPad(int32 pad) {
    getPadCalls++;
    seenGetPad = pad;
    Log('G');
    return nullptr; // result is discarded by PadHandler
}
__attribute__((weak)) uint8 CPad::m_bMapPadOneToPadTwo;

__attribute__((weak)) CControllerConfigManager ControlsManager;

static int32 joyStateCalls;
static int32 seenJoyStatePad;
static const CControllerConfigManager* seenThis;
__attribute__((weak)) void
CControllerConfigManager::UpdateJoyButtonState(int buttons) {
    joyStateCalls++;
    seenJoyStatePad = buttons;
    seenThis = this;
    Log('J');
}

static int32 downCalls, upCalls;
static int32 downButton[16], downPad[16];
static int32 upButton[16], upPad[16];
__attribute__((weak)) void
CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown(
    int32 button, int pad) {
    downButton[downCalls] = button;
    downPad[downCalls] = pad;
    downCalls++;
    seenThis = this;
    Log('D');
}
__attribute__((weak)) void
CControllerConfigManager::UpdateJoyInConfigMenus_ButtonUp(
    int32 button, int pad) {
    upButton[upCalls] = button;
    upPad[upCalls] = pad;
    upCalls++;
    seenThis = this;
    Log('U');
}

#include "../source/game/Core/EventFree2.cpp"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static uint8* StateRow(int32 row) {
    return reinterpret_cast<uint8*>(
               ControlsManager.m_arrJoyButtonState) +
           row * 17;
}

static void Reset() {
    callLog[0] = '\0';
    attachCalls = getPadCalls = joyStateCalls = 0;
    downCalls = upCalls = 0;
    seenThis = nullptr;
    std::memset(ControlsManager.m_arrJoyButtonState, 0,
                sizeof(ControlsManager.m_arrJoyButtonState));
    // Raw row 2 lives past the [2][17] array, inside the
    // manager object, exactly where the original reads it.
    std::memset(StateRow(2), 0, 17);
}

int main() {
    // Attach: rsPAD + PadHandler, result ignored, returns 1
    // even when the attach fails.
    Reset();
    attachResult = 0;
    CHECK(AttachInputDevices() == 1);
    CHECK(attachCalls == 1);
    CHECK(seenAttachType == rsPAD);
    CHECK(seenAttachHandler == &PadHandler);
    CHECK(std::strcmp(callLog, "A") == 0);

    // Unhandled event: param never touched (nullptr ok).
    Reset();
    CHECK(PadHandler(static_cast<RsEvent>(30), nullptr) ==
          rsEVENTNOTPROCESSED);
    CHECK(callLog[0] == '\0');

    // Button down, pad 0, map flag clear -> mapped pad 1.
    // Row 1: i=0 raw 0xAB, odd i set, even i clear, and the
    // never-read 17th byte set to prove it is ignored.
    Reset();
    CPad::m_bMapPadOneToPadTwo = 0;
    uint8* row1 = StateRow(1);
    row1[0] = 0xAB;
    for (int i = 1; i < 16; i++)
        row1[i] = (i % 2) ? 1 : 0;
    row1[16] = 1;
    int32 padParam = 0;
    CHECK(PadHandler(rsPADBUTTONDOWN, &padParam) ==
          rsEVENTPROCESSED);
    CHECK(seenGetPad == 0);
    CHECK(seenJoyStatePad == 1);
    CHECK(seenThis == &ControlsManager);
    CHECK(downCalls == 16 && upCalls == 0);
    CHECK(downButton[0] == 0xAB); // raw byte quirk
    for (int i = 1; i < 16; i++) {
        CHECK(downButton[i] == ((i % 2) ? i + 1 : 0));
        CHECK(downPad[i] == 1);
    }
    CHECK(std::strcmp(callLog, "GJDDDDDDDDDDDDDDDD") == 0);

    // Button up, same state: only i=1..15, inverted, and
    // i=0 is never reported.
    Reset();
    CPad::m_bMapPadOneToPadTwo = 0;
    row1 = StateRow(1);
    row1[0] = 1;
    for (int i = 1; i < 16; i++)
        row1[i] = (i % 2) ? 1 : 0;
    CHECK(PadHandler(rsPADBUTTONUP, &padParam) ==
          rsEVENTPROCESSED);
    CHECK(seenJoyStatePad == 1);
    CHECK(upCalls == 15 && downCalls == 0);
    for (int i = 1; i < 16; i++) {
        CHECK(upButton[i - 1] == ((i % 2) ? 0 : i + 1));
        CHECK(upPad[i - 1] == 1);
    }
    CHECK(std::strcmp(callLog, "GJUUUUUUUUUUUUUUU") == 0);

    // Map flag set (any nonzero byte): mapped pad is 1
    // regardless of the input pad.
    Reset();
    CPad::m_bMapPadOneToPadTwo = 7;
    StateRow(1)[0] = 1;
    padParam = 5;
    CHECK(PadHandler(rsPADBUTTONDOWN, &padParam) ==
          rsEVENTPROCESSED);
    CHECK(seenGetPad == 5);
    CHECK(seenJoyStatePad == 1);
    CHECK(downCalls == 16 && downPad[0] == 1);
    CHECK(downButton[0] == 1);

    // Map flag clear, pad 1 -> mapped pad 2, reading the
    // raw bytes past the [2][17] array (original quirk).
    Reset();
    CPad::m_bMapPadOneToPadTwo = 0;
    StateRow(2)[0] = 3;
    StateRow(2)[15] = 1;
    padParam = 1;
    CHECK(PadHandler(rsPADBUTTONDOWN, &padParam) ==
          rsEVENTPROCESSED);
    CHECK(seenGetPad == 1);
    CHECK(seenJoyStatePad == 2);
    CHECK(downCalls == 16 && downPad[15] == 2);
    CHECK(downButton[0] == 3);
    CHECK(downButton[15] == 16);
    CHECK(downButton[1] == 0);

    if (failures == 0)
        std::printf("test_event_free2: all checks passed\n");
    return failures ? 1 : 0;
}
