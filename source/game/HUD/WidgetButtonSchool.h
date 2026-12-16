#pragma once

#include "WidgetButton.h" // CWidgetButton base (canonical)

// CWidgetButtonSchool — FrontEnd/WidgetButtonSchool.cpp in the
// original (DWARF WidgetButtonSchool.h:6, byte_size 0x1C8,
// public CWidgetButton). All 5 ledger symbols reimplemented in
// WidgetButtonSchool.cpp / inline below from the arm64
// disassembly at 0x374FA8..0x37520C of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF carries none):
// textureName/pos go to the base, text is copied into
// m_szText, widgetFlags (int in DWARF, TERAMATI) is passed
// through as the base widget flags, mapping to the base.
// m_szText is public here so VALIDATE_OFFSET and the host test
// can name it (layout/mangling unaffected); DWARF carries no
// accessibility for it, so its original access is BELUM
// TERBUKTI. It reuses the CWidgetButton tail padding at 0xC4
// (TERAMATI).

class CWidgetButtonSchool : public CWidgetButton {
public:
    char m_szText[256]; // 0xC4, GXT key drawn by Draw()
    // pad 0x1C4..0x1C7 (size 0x1C8, alignment 8)

    // 0x374FA8 (C1=C2, one address).
    CWidgetButtonSchool(char const* textureName,
                        WidgetPosition const& pos,
                        char const* text, int32 widgetFlags,
                        HIDMapping mapping);
    // Inline in the original (only weak D0 0x3751C4, no
    // D1/D2 symbol, TERAMATI; vtable slot 0 points at
    // CWidgetButton's D2). Defined inline here too.
    ~CWidgetButtonSchool() override {}

    // Inline in the original (weak 0x375200, TERAMATI).
    char const* GetName() override { return "BTN SCHOOL"; }
                          // slot 2
    void Draw() override; // 0x37500C, vtable slot 5
};
VALIDATE_SIZE(CWidgetButtonSchool, 0x1C8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetButtonSchool, m_szText, 0xC4);
#pragma GCC diagnostic pop
