#pragma once

#include "../../core/Types.h"

// CCredits — Renderer/credits.h:18 in the original (DWARF
// byte_size 1, all-static, no vtable). All 7 ledger CCredits
// symbols reimplemented in Credits.cpp from the arm64
// disassembly of the locked target build (SHA-256
// 12527bfd...): Render 0x54796C, RenderCredits 0x5479C4,
// PrintCreditText 0x54DAA8, PrintCreditSpace 0x54DBF8,
// Start 0x6C85A8, Stop 0x6C85D4, Update 0x6C85E4.
// Status: reversed, NOT verified on device (verified only
// after Farhan's real-device test).
//
// Layout/signatures are DWARF (TERAMATI) unless marked
// INFERENSI / BELUM TERBUKTI. bCreditsGoing is plain bool in
// DWARF (credits.h:21, 0xCC7E84); CreditsStartTime is UInt32
// (credits.h:22, 0xCC7E88). GxtChar is spelled uint16 here
// (mangles as 't', same as HUD/Font.h's alias).
//
// NOTE (integration/dedupe, coordinator): Credits.cpp includes
// HUD/Font.h (canonical CFont/CRGBA), Core/Text.h (TheText)
// and Core/Timer.h (CTimer). It deliberately does NOT include
// Renderer/Sprite2d.h, HUD/MobileMenu.h or Core/Camera.h:
// Font.h's CRGBA/CRect/CSprite2d copies clash with those
// headers (see Font.h/Sprite2d.h dedupe notes), so gMobileMenu,
// TheCamera, RsGlobal, printingCredits, DefinedState2d,
// CCamera::DrawBordersForWideScreen and CWidgetButton::Draw
// are reached through asm-labelled externs in Credits.cpp,
// the same pattern as HUD/Hud.cpp.

class CCredits {
public:
    static bool bCreditsGoing;       // 0xCC7E84
    static uint32 CreditsStartTime;  // 0xCC7E88

    static void Start();  // 0x6C85A8
    static void Stop();   // 0x6C85D4
    static void Update(); // 0x6C85E4
    static void Render(); // 0x54796C
    static void RenderCredits(); // 0x5479C4

    // credits.h:34. Param names INFERENSI from use: the first
    // float is never read in the body (quirk, TERAMATI) and
    // callers do not set it; scale drives CFont::SetScale and
    // the line advance (scale * 20), scroll is subtracted from
    // screen height + line to get the print y, highlight picks
    // white (255) over grey (210) for the foreground pass.
    static void PrintCreditText(float /*unused*/, float scale,
                                uint16* text, uint32& line,
                                float scroll, bool highlight);
    // 0x54DBF8: line = (uint32)((float)line + scale * 25).
    static void PrintCreditSpace(float scale, uint32& line);
};
VALIDATE_SIZE(CCredits, 0x1);
