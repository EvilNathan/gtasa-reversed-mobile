#include "WidgetButtonMissionStart.h"

// CWidgetButtonMissionStart, reversed from libGTASA.so arm64
// 0x374E34..0x374F20 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. GetName/destructor are inline
// in the header, as in the original (weak symbols only).

// 0x374E34. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1) and widget flags to 0xC80 =
// WIDGET_FLAG_PULSATE (128) | 1024 | 2048, both TERAMATI
// immediates; bits 1024/2048 have no named constant in this
// TU's DWARF (BELUM TERBUKTI what they mean; CWidgetButton's
// ctor also forces CIRCULAR|PRESERVE_ASPECT on top). The
// mapping is the caller's, passed through (TERAMATI), unlike
// most sibling buttons. No fill sprite is set (TERAMATI).
CWidgetButtonMissionStart::CWidgetButtonMissionStart(
    char const* textureName, WidgetPosition const& pos,
    HIDMapping mapping)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    WIDGET_FLAG_PULSATE | 1024u | 2048u,
                    mapping) {}

// 0x374E74. If the vehicle-bomb widget (m_pWidgets[25],
// 0xC8/8) exists and is enabled, this button disables
// itself; then the same check runs for the grab widget
// (m_pWidgets[66], 0x210/8); only then does the base update
// run (TERAMATI, including the order). WidgetIDs values are
// TouchInterface.h's (TERAMATI there). Quirks kept:
// - SetEnabled(false) runs before CWidgetButton::Update, so
//   the base update already sees this button disabled.
// - Both checks always run: with both widgets enabled,
//   SetEnabled(false) is called twice in one frame, and the
//   second GetEnabled() is still evaluated after the first
//   disable (TERAMATI).
// - Nothing ever re-enables this button here; re-enabling
//   is left to whoever owns it (INFERENSI from the absence
//   of any SetEnabled(true) in this TU).
void CWidgetButtonMissionStart::Update() {
    enum {
        WIDGET_VEHICLE_BOMB = 25,
        WIDGET_GRAB = 66,
    };
    CWidget* bomb = CTouchInterface::m_pWidgets[WIDGET_VEHICLE_BOMB];
    if (bomb && bomb->GetEnabled())
        SetEnabled(false);
    CWidget* grab = CTouchInterface::m_pWidgets[WIDGET_GRAB];
    if (grab && grab->GetEnabled())
        SetEnabled(false);
    CWidgetButton::Update();
}
