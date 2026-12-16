#pragma once

#include "Widget.h" // CWidget base (canonical)

// CWidgetReplay — FrontEnd/WidgetReplay.cpp in the original
// (DWARF WidgetReplay.h:15, byte_size 0xC0, vtable 0x82AE18).
// All 9 ledger symbols (C1/C2 share 0x3871E8) reimplemented in
// WidgetReplay.cpp from the arm64 disassembly at
// 0x3871E8..0x3874F8 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Members
// are public in the original too (DWARF accessibility).
// startRecordTime is NOT initialised by the ctor (TERAMATI
// quirk, kept). The destructor and GetName are inline in the
// original (weak symbols 0x38747C D2 / 0x3874B0 D0 / 0x3874EC,
// TERAMATI; no D1 symbol), so they are inline here too.
//
// NOTE (integration/dedupe, coordinator): HUD/TouchInterface.h,
// HUD/SelectScreen.h (MobileSettingsEntry) and
// Renderer/Sprite2d.h carry their own CRGBA/CRect/CSprite2d
// copies and cannot be included next to HUD/Widget.h; the
// CSprite2d::Draw overload Widget.h lacks, the
// MobileSettings::settings storage, isRecording and OS_TimeMS
// are reached through asm-labelled externals in
// WidgetReplay.cpp until the canonical headers are deduped
// (same pattern as WidgetButton.cpp/WidgetWager.cpp).
// Core/Timer.h has no such conflict and is included there.

class CWidgetReplay : public CWidget {
public:
    CSprite2d mSpriteCrossHairs;      // 0xA8
    bool ResponseWidgetActive;        // 0xB0
    bool GangWidgetActive;            // 0xB1
    bool waitingForSave;              // 0xB2
    bool screenRecordingTouched;      // 0xB3
    bool displayingRecordingTexture;  // 0xB4
    // pad 0xB5..0xB7
    uint32 startRecordTime;           // 0xB8 (uninitialised)
    // pad 0xBC

    CWidgetReplay(char const* pszSprite,
                  WidgetPosition const& widgetPos);
    // 0x3871E8 (C1 and C2 aliases)
    ~CWidgetReplay() override {} // 0x38747C D2 / 0x3874B0 D0

    char const* GetName() override { return "Replay"; }
    // 0x3874EC, slot 2
    void Update() override;          // 0x387270, slot 0x21
    void Draw() override;            // 0x387444, slot 5
    void OnReleasedTouch() override; // 0x387340, slot 0x17
    void ForceStopRecording();       // 0x387300, non-virtual
};
VALIDATE_SIZE(CWidgetReplay, 0xC0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidgetReplay, mSpriteCrossHairs, 0xA8);
VALIDATE_OFFSET(CWidgetReplay, ResponseWidgetActive, 0xB0);
VALIDATE_OFFSET(CWidgetReplay, GangWidgetActive, 0xB1);
VALIDATE_OFFSET(CWidgetReplay, waitingForSave, 0xB2);
VALIDATE_OFFSET(CWidgetReplay, screenRecordingTouched, 0xB3);
VALIDATE_OFFSET(CWidgetReplay, displayingRecordingTexture, 0xB4);
VALIDATE_OFFSET(CWidgetReplay, startRecordTime, 0xB8);
#pragma GCC diagnostic pop
