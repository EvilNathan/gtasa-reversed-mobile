#include "WidgetButtonDrop.h"

// CWidgetButtonDrop, reversed from libGTASA.so arm64
// 0x3756AC..0x375734 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. GetName/destructor are inline
// in the header, as in the original (weak symbols only).

// 0x3756AC. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1) and widget flags to 0xC00 (the
// individual flag names for bits 0x400/0x800 are BELUM
// TERBUKTI; Widget.h declares no constants for them, and the
// base forces CIRCULAR|PRESERVE_ASPECT on top, TERAMATI);
// the mapping is passed through unchanged (TERAMATI: the
// caller picks e.g. HID_MAPPING_DROP_CRANE /
// HID_MAPPING_DROP_ITEM). No fill sprite is set, unlike most
// sibling buttons (TERAMATI).
CWidgetButtonDrop::CWidgetButtonDrop(char const* textureName,
                                     WidgetPosition const& pos,
                                     HIDMapping mapping)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    0xC00, mapping) {}
