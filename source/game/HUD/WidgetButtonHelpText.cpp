#include "WidgetButtonHelpText.h"

// CWidgetButtonHelpText, reversed from libGTASA.so arm64
// 0x374820..0x3748A8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. Draw/GetName/destructor are inline in
// the header, as in the original (weak symbols only).

// 0x374820. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 4 and the
// mapping to HID_MAPPING_UNKNOWN (0), all TERAMATI immediates
// passed to CWidgetButton's ctor. Flag bit 4 has no named
// constant in this TU's DWARF (BELUM TERBUKTI what it means;
// CWidgetButton's ctor also forces CIRCULAR|PRESERVE_ASPECT
// on top). No fill sprite is set (TERAMATI: the ctor body is
// only the base call plus the vptr store).
CWidgetButtonHelpText::CWidgetButtonHelpText(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 4,
                    HID_MAPPING_UNKNOWN) {}
