#include "WidgetButtonRocket.h"

// CWidgetButtonRocket, reversed from libGTASA.so arm64
// 0x374F20..0x374FA8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. GetName/destructor are inline
// in the header, as in the original (weak symbols only).

// 0x374F20. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 0 (the base
// forces CIRCULAR|PRESERVE_ASPECT on top, TERAMATI) and the
// mapping to HID_MAPPING_FLIGHT_PRIMARY_ATTACK (89), all
// TERAMATI immediates. No fill sprite is set, unlike most
// sibling buttons (TERAMATI).
CWidgetButtonRocket::CWidgetButtonRocket(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    HID_MAPPING_FLIGHT_PRIMARY_ATTACK) {}

// 0x374F5C. A bare tail branch to CWidgetButton::Update
// (TERAMATI): the override adds nothing of its own, quirk
// kept (it still occupies vtable slot 0x21).
void CWidgetButtonRocket::Update() { CWidgetButton::Update(); }
