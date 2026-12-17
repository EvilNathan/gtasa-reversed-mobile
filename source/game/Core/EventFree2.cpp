// EventFree2 — win/event.cpp, see EventFree2.h. Status:
// reversed, NOT verified on device.
#include "EventFree2.h"

// 0x709D5C (event.cpp:880). Static exactly as in the
// original, so the symbol is _ZL10PadHandler7RsEventPv.
static RsEventStatus PadHandler(RsEvent event, void* param) {
    if (event != rsPADBUTTONDOWN && event != rsPADBUTTONUP)
        return rsEVENTNOTPROCESSED;

    int32 pad = *static_cast<int32*>(param);
    CPad::GetPad(pad); // result discarded (TERAMATI)
    // csinc: map flag clear -> pad + 1, set -> 1 (quirk).
    pad = CPad::m_bMapPadOneToPadTwo == 0 ? pad + 1 : 1;
    ControlsManager.UpdateJoyButtonState(pad);

    // Raw state bytes: bool[2][17] at +0x38EC, row stride 17.
    const uint8* state =
        reinterpret_cast<const uint8*>(
            ControlsManager.m_arrJoyButtonState) +
        pad * 17;
    if (event == rsPADBUTTONDOWN) {
        // i = 0 passes the raw byte, not state[0] ? 1 : 0.
        ControlsManager.UpdateJoyInConfigMenus_ButtonDown(
            state[0], pad);
        for (int32 i = 1; i < 16; i++)
            ControlsManager.UpdateJoyInConfigMenus_ButtonDown(
                state[i] ? i + 1 : 0, pad);
    } else {
        // i = 0 is never reported on button-up (quirk).
        for (int32 i = 1; i < 16; i++)
            ControlsManager.UpdateJoyInConfigMenus_ButtonUp(
                state[i] ? 0 : i + 1, pad);
    }
    return rsEVENTPROCESSED;
}

// 0x709D38 (event.cpp:901). Attach result ignored; always 1.
int32 AttachInputDevices() {
    RsInputDeviceAttach(rsPAD, &PadHandler);
    return 1;
}
