#include "WidgetButtonZoom.h"

// CWidgetButtonZoom, reversed from libGTASA.so arm64
// 0x3765F8..0x3766C4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
// CHID::GetInputType() 0x3472C8, returns HIDInputType
// (HID.h, TERAMATI there: TOUCH=0, JOYPAD=1, KEYBOARD=2);
// the enum type cannot be named here (see header note).
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");
} // namespace ext

namespace {
// HIDInputType value compared against in Update (TERAMATI).
enum { HID_INPUT_TYPE_KEYBOARD = 2 };
} // namespace

// 0x3765F8. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1) and widget flags to 0xC00 (the
// individual flag names for bits 0x400/0x800 are BELUM
// TERBUKTI; Widget.h declares no constants for them, same
// as CWidgetButtonSwapWeapons), while the mapping is the
// caller's, passed through unchanged (TERAMATI). The base
// forces CIRCULAR|PRESERVE_ASPECT on top of 0xC00.
CWidgetButtonZoom::CWidgetButtonZoom(
    char const* pszSprite, WidgetPosition const& WidgetPos,
    HIDMapping Mapping)
    : CWidgetButton(pszSprite, WidgetPos, BUTTON_FLAGS_TURNS_RED,
                    0xC00, Mapping) {}

// 0x376638. Base update first (so it still sees the previous
// frame's flags, TERAMATI order), then bits 0xC00 of
// m_nFlags are forced on — and forced back off again in the
// same call while the input type is KEYBOARD (2, TERAMATI).
// Quirks kept: the set-then-maybe-clear runs every frame,
// so on keyboard the bits are cleared even if something
// else set them, and off keyboard they are set even if
// something else cleared them; no other flag bit is touched.
void CWidgetButtonZoom::Update() {
    CWidgetButton::Update();
    m_nFlags |= 0xC00;
    if (ext::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
        m_nFlags &= ~0xC00u;
}
