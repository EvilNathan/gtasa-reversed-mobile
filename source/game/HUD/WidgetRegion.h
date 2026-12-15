#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetRegion — FrontEnd/WidgetRegion.cpp in the original
// (DWARF WidgetRegion.h:13, byte_size 0xA8). All 10 ledger rows
// (9 unique functions; C1/C2 share 0x37FED4) reimplemented in
// WidgetRegion.cpp from the arm64 disassembly at
// 0x37FED4..0x380298 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build (TERAMATI)
// unless marked INFERENSI / BELUM TERBUKTI. The class adds no
// members of its own (DWARF: inheritance only, size == base
// 0xA8, TERAMATI), so there are no own offsets to validate;
// base offsets are validated in HUD/Widget.h. GetName/IsRegion
// and the destructor are inline in the original (weak symbols
// 0x380284/0x380290/0x380260, TERAMATI; no D1/D2 symbol), so
// they are inline here too. DrawFrame/StretchX/StretchY are
// non-virtual (DWARF, TERAMATI); parameter names are INFERENSI
// (DWARF carries types only).
//
// NOTE (integration/dedupe, coordinator): this header is the
// canonical owner of CWidgetRegion. HUD/WidgetRegionLook.h
// still carries a minimal CWidgetRegion declaration (size
// 0xA8), so including both headers in one TU is a redefinition
// until the coordinator replaces that declaration (and the
// WidgetRegionMove/SteeringSelection/TouchLayoutSelection
// includes that reuse it) with this header. TouchInterface.h /
// Font.h are deliberately not included here: their canonical
// CTouchInterface/CFont declarations conflict with the minimal
// ones in HUD/Widget.h, and CWidgetRegion calls neither.

class CWidgetRegion : public CWidget {
public:
    CWidgetRegion(char const* textureName,
                  WidgetPosition const& pos, int32 flags,
                  HIDMapping mapping); // 0x37FED4
    ~CWidgetRegion() override {}       // 0x380260 (D0, weak)

    void Draw() override;              // 0x37FF08, slot 5
    void DrawFrame(float corner, CRect rect,
                   float alpha);       // 0x37FF88, non-virtual
    char const* GetName() override { return "RGN"; } // 0x380284
    bool IsRegion() override { return true; }        // 0x380290
    float StretchX(float value);       // 0x37FF30, non-virtual
    float StretchY(float value);       // 0x37FF5C, non-virtual
    void Update() override;            // 0x37FF04, slot 33
};
VALIDATE_SIZE(CWidgetRegion, 0xA8);
