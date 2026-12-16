#include "WidgetButtonTargeting.h"

// CWidgetButtonTargeting, reversed from libGTASA.so arm64
// 0x3753C0..0x375448 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

// 0x3753C0. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 0 (the base
// forces CIRCULAR|PRESERVE_ASPECT on top, TERAMATI) and the
// mapping to HID_MAPPING_ENTER_AND_EXIT_TARGETING (36,
// TERAMATI). Nothing else: the body is just the base call
// plus the vtable store (TERAMATI).
CWidgetButtonTargeting::CWidgetButtonTargeting(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    HID_MAPPING_ENTER_AND_EXIT_TARGETING) {}

// 0x3753FC. A bare tail branch to CWidgetButton::Update
// (0x37362C, TERAMATI): the override adds nothing of its
// own, quirk kept — it still occupies vtable slot 0x21.
void CWidgetButtonTargeting::Update() {
    CWidgetButton::Update();
}
