#include "WidgetReplay.h"

#include "../Core/Timer.h" // CTimer (canonical, reversed)

// CWidgetReplay, reversed from libGTASA.so arm64
// 0x3871E8..0x3874F8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
uint32 OS_TimeMS() asm("_Z9OS_TimeMSv");        // 0x321F68
extern bool isRecording asm("isRecording");     // 0x8EA200, 1 byte
// MobileSettings::settings (0x8BEB38). Only the int32 at
// +0x5B0 is read (TERAMATI); with the entry stride 0x28 and
// value offset 0x10 from HUD/SelectScreen.h that is
// settings[36].value, MS_ReplayKit (INFERENSI).
extern char MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE");

} // namespace ext

namespace {
int32 ReplayKitSetting() {
    return *reinterpret_cast<int32*>(
        ext::MobileSettings_settings + 0x5B0);
}
} // namespace

// 0x3871E8. Base flags 0x402 (PRESERVE_ASPECT | 0x400, the
// 0x400 bit has no name in Widget.h's DWARF) and
// HID_MAPPING_REPLAY (TERAMATI). Colour is red at alpha 0 and
// the extra padding scale is 4 (TERAMATI); all five bools
// start false, startRecordTime is left uninitialised
// (TERAMATI quirk).
CWidgetReplay::CWidgetReplay(char const* pszSprite,
                             WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 0x402, HID_MAPPING_REPLAY),
      ResponseWidgetActive(false), GangWidgetActive(false),
      waitingForSave(false), screenRecordingTouched(false),
      displayingRecordingTexture(false) {
    m_Color = CRGBA(255, 0, 0, 0);
    m_fExtraPaddingScale = 4.0f;
}

// 0x387270. While paused, a pending save-wait ends the user
// pause (TERAMATI: EndUserPause runs even when only the code
// pause is set). With ReplayKit on and the recording texture
// showing, the sprite is reset to "circle" and both recording
// flags clear — every frame until then (TERAMATI).
void CWidgetReplay::Update() {
    CWidget::Update();
    ManageAlpha();
    if ((CTimer::m_UserPause || CTimer::m_CodePause) &&
        waitingForSave) {
        CTimer::EndUserPause();
        waitingForSave = false;
    }
    if (ReplayKitSetting() != 0 &&
        displayingRecordingTexture) {
        SetTexture(m_Sprite, (char*)"circle", true);
        screenRecordingTouched = false;
        displayingRecordingTexture = false;
    }
}

// 0x387300. Quirk (TERAMATI): displayingRecordingTexture and
// waitingForSave are NOT cleared here, unlike the stop path
// in OnReleasedTouch.
void CWidgetReplay::ForceStopRecording() {
    SetTexture(m_Sprite, (char*)"circle", true);
    ext::isRecording = false;
    screenRecordingTouched = false;
}

// 0x387340. A release while paused only ends the pause
// (waitingForSave cleared, TERAMATI). Otherwise, with
// ReplayKit on: stopping resets the sprite to "circle",
// starts a user pause and sets waitingForSave; starting sets
// the sprite to "white", isRecording and both recording
// flags, and stamps startRecordTime. Quirk (TERAMATI): a
// release with screenRecordingTouched already set (and not
// recording) calls OS_TimeMS and discards the result.
void CWidgetReplay::OnReleasedTouch() {
    if (CTimer::m_UserPause || CTimer::m_CodePause) {
        CTimer::EndUserPause();
        waitingForSave = false;
        return;
    }
    if (ResponseWidgetActive)
        return;
    if (GangWidgetActive)
        return;
    if (ReplayKitSetting() == 0)
        return;
    if (ext::isRecording) {
        SetTexture(m_Sprite, (char*)"circle", true);
        displayingRecordingTexture = false;
        CTimer::StartUserPause();
        screenRecordingTouched = false;
        ext::isRecording = false;
        waitingForSave = true;
    } else if (screenRecordingTouched) {
        ext::OS_TimeMS(); // result discarded (quirk)
    } else {
        SetTexture(m_Sprite, (char*)"white", true);
        ext::isRecording = true;
        startRecordTime = ext::OS_TimeMS();
        screenRecordingTouched = true;
        displayingRecordingTexture = true;
    }
}

// 0x387444. Hidden while the response/gang widgets are
// active or at alpha 0; draws the base m_Sprite, never
// mSpriteCrossHairs (TERAMATI).
void CWidgetReplay::Draw() {
    if (ResponseWidgetActive || GangWidgetActive)
        return;
    if (m_Color.a == 0)
        return;
    if (m_Sprite.m_pTexture)
        ext::SpriteDraw(m_Sprite, m_RectScreen, m_Color);
}
