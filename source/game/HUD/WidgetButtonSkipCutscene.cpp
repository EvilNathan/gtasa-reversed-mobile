#include "WidgetButtonSkipCutscene.h"

// CWidgetButtonSkipCutscene, reversed from libGTASA.so arm64
// 0x37520C..0x3752D0 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. Draw/GetName/destructor are inline in
// the header, as in the original (weak symbols only).

namespace ext { // external symbols, original mangled names
// CHID::GetInputType() 0x3472C8. Returns HIDInputType
// (0=TOUCH, 1=JOYPAD, 2=KEYBOARD, TERAMATI in HUD/HID.h); the
// enum type cannot be named here without HUD/HID.h, which
// redefines CHID/HIDMapping next to HUD/Widget.h, so the
// int32 return carries its value.
int32 HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
} // namespace ext

// 0x37520C. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to
// WIDGET_FLAG_ALT_INPUT_BACK (8192) | 4 and the mapping to
// HID_MAPPING_SKIP_CUTSCENE (41), all TERAMATI immediates.
// Flag bit 4 has no named constant in this TU's DWARF
// (BELUM TERBUKTI what it means; CWidgetButton's ctor also
// forces CIRCULAR|PRESERVE_ASPECT on top). No fill sprite is
// set, unlike most sibling buttons (TERAMATI).
CWidgetButtonSkipCutscene::CWidgetButtonSkipCutscene(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    WIDGET_FLAG_ALT_INPUT_BACK | 4,
                    HID_MAPPING_SKIP_CUTSCENE) {}

// 0x375248. Widget flag 2048 (no named constant in this TU's
// DWARF, BELUM TERBUKTI its name; in
// CWidgetButtonAnimated::Draw it gates the HID help icon) is
// cleared when the input type is KEYBOARD (2) and set for
// every other input type, then the base update runs
// (TERAMATI, including the order: the flag is written before
// CWidgetButton::Update, and GetInputType is called first).
void CWidgetButtonSkipCutscene::Update() {
    if (ext::HIDGetInputType() == 2)
        m_nFlags &= ~2048u;
    else
        m_nFlags |= 2048u;
    CWidgetButton::Update();
}
