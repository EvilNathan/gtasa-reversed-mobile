#include "WidgetRegionSwipeRadio.h"

#include <cstring>

// CWidgetRegionSwipeRadio, reversed from libGTASA.so arm64
// 0x385EB0..0x386054 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

// 0x385EB0. Flags 0, HID mapping unknown (TERAMATI registers);
// nothing else is initialised (no own members).
CWidgetRegionSwipeRadio::CWidgetRegionSwipeRadio(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_UNKNOWN) {}

// 0x385EE8. HID radio-prev (12, TERAMATI immediate): if CHID
// replaces it, the HID release alone decides and touch swipe is
// never consulted, even when not released (quirk, TERAMATI);
// otherwise an implemented-and-released HID mapping also counts,
// but implemented-and-not-released falls back to the base touch
// swipe (TERAMATI branch structure).
bool CWidgetRegionSwipeRadio::IsSwipedLeft() {
    if (CHID::Replaces(HID_MAPPING_RADIO_PREV_STATION))
        return CHID::IsReleased(HID_MAPPING_RADIO_PREV_STATION);
    if (CHID::Implements(HID_MAPPING_RADIO_PREV_STATION) &&
        CHID::IsReleased(HID_MAPPING_RADIO_PREV_STATION))
        return true;
    return CWidget::IsSwipedLeft();
}

// 0x385F4C. Same structure as IsSwipedLeft with HID radio-next
// (13, TERAMATI immediate) and the base right swipe.
bool CWidgetRegionSwipeRadio::IsSwipedRight() {
    if (CHID::Replaces(HID_MAPPING_RADIO_NEXT_STATION))
        return CHID::IsReleased(HID_MAPPING_RADIO_NEXT_STATION);
    if (CHID::Implements(HID_MAPPING_RADIO_NEXT_STATION) &&
        CHID::IsReleased(HID_MAPPING_RADIO_NEXT_STATION))
        return true;
    return CWidget::IsSwipedRight();
}

// 0x385FB0. The help icon mapping is chosen by substring, not
// equality: any name containing "widget_swipe_radio_up" gets
// radio-prev (12), everything else radio-next (13) (TERAMATI
// strstr + immediates; note "up" maps to prev, not next). The
// trailing CHID flag is false (TERAMATI). A null name would be
// passed straight to strstr (no check, TERAMATI).
void CWidgetRegionSwipeRadio::DrawHelpIcon(char const* name,
                                           float x, float y,
                                           float z, int32 type) {
    HIDMapping mapping =
        std::strstr(name, "widget_swipe_radio_up")
            ? HID_MAPPING_RADIO_PREV_STATION
            : HID_MAPPING_RADIO_NEXT_STATION;
    CHID::DrawHelpIcon(name, mapping, x, y, z, type, false);
}
