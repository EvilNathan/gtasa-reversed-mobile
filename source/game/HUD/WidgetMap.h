#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetMap — FrontEnd/WidgetMap.cpp in the original
// (DWARF WidgetMap.h:13, byte_size 0xA8, public CWidget at
// offset 0, no own members, TERAMATI). All 5 ledger rows
// (4 unique functions; C1/C2 share 0x37C1C4) reimplemented
// in WidgetMap.cpp / inline below from the arm64
// disassembly at 0x37C1C4..0x37C274 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// GetName (weak 0x37C268) and the destructor (only the
// deleting D0 weak 0x37C244 exists, no D1/D2 symbol,
// TERAMATI) are inline in the original header
// (WidgetMap.h:17/19), so they are inline here too (the
// arm64 object likewise carries only the weak D0).

class CWidgetMap : public CWidget {
public:
    // Parameter names pszSprite/WidgetPos are DWARF
    // (TERAMATI, WidgetMap.cpp:14).
    CWidgetMap(char const* pszSprite,
               WidgetPosition const& WidgetPos); // 0x37C1C4
    ~CWidgetMap() override {} // weak D0 0x37C244, see above

    char const* GetName() override { return "Map"; } // slot 2
    bool IsTouched(CVector2D* coords) override; // 0x37C1FC,
                                                // slot 0x14
};
VALIDATE_SIZE(CWidgetMap, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited members IsTouched/ctor rely on (base layout
// itself is validated in HUD/Widget.h).
VALIDATE_OFFSET(CWidgetMap, m_nTouchIndex, 0x84);
VALIDATE_OFFSET(CWidgetMap, m_nFlags, 0x8C);
#pragma GCC diagnostic pop
