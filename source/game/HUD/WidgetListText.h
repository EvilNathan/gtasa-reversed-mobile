#pragma once

#include "WidgetList.h" // CWidgetList base (canonical)

// CWidgetListText — FrontEnd/WidgetListText.cpp in the original
// (DWARF WidgetListText.h:13, byte_size 0x12108, vtable
// 0x828ED8). All 6 ledger symbols reimplemented in
// WidgetListText.cpp from the arm64 disassembly at
// 0x37BD2C..0x37C1C4 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The class adds no
// instance members: its size equals CWidgetList's (TERAMATI).
// The only member is the static m_fLastScroll (0x8EA1DC), shared
// by every instance (quirk, TERAMATI). Ctor parameter names are
// DWARF (TERAMATI). Members are public here so VALIDATE_OFFSET
// and the host test can name them (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): HUD/Font.h carries its
// own CRGBA/CRect/CSprite2d copies and cannot be included next
// to HUD/Widget.h (via WidgetList.h); the CFont methods Widget.h
// lacks are reached through asm-labelled externals in
// WidgetListText.cpp until the canonical headers are deduped.
// The destructor and GetName are inline in the original (weak
// symbols 0x37C164 D0 / 0x37C1B8, TERAMATI; the vtable D1 slot
// points at CWidgetList's D2 and there is no D1/D2 symbol for
// this class), so they are inline here too; the arm64 object
// likewise emits only D0 and references CWidgetList's D2 from
// the vtable (TERAMATI, nm).

class CWidgetListText : public CWidgetList {
public:
    static float m_fLastScroll; // 0x8EA1DC

    CWidgetListText(char const* pszSprite,
                    WidgetPosition const& WidgetPos,
                    char const** pszEntries, int32 nNumEntries,
                    bool bAlphabetize, bool bLocalize,
                    bool bShowNumbers);
    // 0x37BD2C (C1 and C2 aliases)
    ~CWidgetListText() override {} // 0x37C164 (D0 only)

    void Draw() override;              // 0x37BE00, slot 5
    char const* GetName() override { return "ListText"; }
    // 0x37C1B8, slot 2
    void Update() override;            // 0x37BDC8, slot 33

    // Declared in DWARF (WidgetListText.h:27-28) with no symbol
    // in the binary and no artificial this parameter, i.e.
    // static and header-inline in the original (TERAMATI);
    // bodies INFERENSI: m_fLastScroll is the only static member
    // they can touch, and the ctor/Update pair already reads and
    // writes it exactly this way. BELUM TERBUKTI at a call site.
    static void SetScroll(float scroll) { m_fLastScroll = scroll; }
    static float GetScroll() { return m_fLastScroll; }
};
VALIDATE_SIZE(CWidgetListText, 0x12108);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited members this class reads/writes directly (TERAMATI
// offsets in the ctor/Update/Draw disassembly); the class itself
// adds no instance member to validate.
VALIDATE_OFFSET(CWidgetListText, m_fRowHeight, 0x120CC);
VALIDATE_OFFSET(CWidgetListText, m_fScroll, 0x120D0);
VALIDATE_OFFSET(CWidgetListText, m_fTextScale, 0x120E0);
#pragma GCC diagnostic pop
