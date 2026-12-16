#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetSaveNotification — FrontEnd/WidgetSaveNotification.cpp in
// the original (DWARF WidgetSaveNotification.h:15, byte_size
// 0xB0). All 7 ledger symbols (C1/C2 alias, Update, Draw, EndSave,
// D0, GetName) reimplemented in WidgetSaveNotification.cpp from
// the arm64 disassembly at 0x3877F8..0x387B20 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. Members have no DWARF
// accessibility (private in the original); public here so
// VALIDATE_OFFSET and the host test can name them (layout and
// mangling unaffected). m_fTimeRemaining sits at 0xA4, in the
// tail padding of the 0xA8-byte CWidget base (TERAMATI).
//
// NOTE (integration/dedupe, coordinator): CFont/CSprite2d
// declarations come from HUD/Widget.h (minimal); the methods it
// lacks (SetRightJustifyWrap, GetStringWidth, GetHeight, 4-colour
// DrawRect) plus CText/TheText and RsGlobal are reached through
// asm-labelled externals in WidgetSaveNotification.cpp until the
// canonical headers are deduped. The destructor is inline in the
// original (vtable D1 slot points at CWidget's D2, only D0 is
// its own symbol, TERAMATI), hence = default here.

class CWidgetSaveNotification : public CWidget {
public:
    float m_fTimeRemaining; // 0xA4 (base tail padding)
    float m_fTimeEnabled;   // 0xA8

    CWidgetSaveNotification(char const* textureName,
                            WidgetPosition const& pos); // 0x3877F8
    ~CWidgetSaveNotification() override = default; // D0 0x387AF0

    void Draw() override;           // 0x387894
    char const* GetName() override; // 0x387B14
    void Update() override;         // 0x387834

    // Declared in DWARF (line 30), no symbol in the binary, so
    // inline in the original. Body INFERENSI from EndSave/Update:
    // EndSave measures from m_fTimeEnabled and Update only forces
    // m_bEnabled while m_fTimeRemaining > 0, so StartSave must
    // stamp the time and enable the widget for the notification
    // to show during the save. Exact body BELUM TERBUKTI.
    void StartSave() {
        m_fTimeEnabled = (float)m_fTime;
        m_bEnabled = true;
    }
    void EndSave(); // 0x387AB8
};
VALIDATE_SIZE(CWidgetSaveNotification, 0xB0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetSaveNotification, m_fTimeRemaining, 0xA4);
VALIDATE_OFFSET(CWidgetSaveNotification, m_fTimeEnabled, 0xA8);
#pragma GCC diagnostic pop
