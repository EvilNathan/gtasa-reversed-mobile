// DownloadScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 3631). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor hard-codes DownloadFileCount = 12 and re-reads
//   it on every loop iteration. isDownloaded is only ever
//   set (never cleared when the service says no), so a stale
//   true counts as downloaded; needsAmazonDownload is only
//   ever set here too, never cleared, so it stays true from
//   an earlier screen even when everything is downloaded.
//   Sizes are rounded up per file as (size >> 20) + 1 MB
//   and the sprintf format is "%s;%d" even though size is
//   unsigned. askedForRetry is zeroed before the loop,
//   curPercent only after it.
// - Render sets IsDownloadBack only around the base
//   CharSelectScreen::Render call, calls GetMenuLeft three
//   times (title pos, title width, slider pos) and
//   GetMenuRight twice, and draws the slider with
//   drawNub = false / alpha = 255 / unused = false.
// - The retry prompt is pushed from inside Render, once per
//   error: askedForRetry is set before the YesNoScreen is
//   allocated, the subtitle is FES_R81 only for error 4
//   (FES_RTY otherwise), and the screen is pushed pending
//   (MenuScreen::PushScreen(screen, false) inlined).
// - OnBack and CancelDownload are identical: both write 1
//   to RsGlobal + 0x14 (quit) and ignore this/data.
//   RetryDownload dereferences its data pointer unchecked.
#include "DownloadScreen.h"

#include <cstdio>

// ---- external globals (asm-labelled to original symbols) ----
extern int32 DownloadFileCount asm("DownloadFileCount");
// 0x8BE760
extern uint32 TotalDownloadSizeMB asm("TotalDownloadSizeMB");
// 0x8BE764
extern uint32 TotalDownloadPayloadMB
    asm("TotalDownloadPayloadMB"); // 0x8BE768
extern uint32 TotalSizeDownloadedMB asm("TotalSizeDownloadedMB");
// 0x8BE76C
extern bool needsAmazonDownload asm("needsAmazonDownload");
// 0x8BE771
extern int32 CurrentDownloadingError
    asm("CurrentDownloadingError"); // 0x8BE778
extern bool IsDownloadBack asm("IsDownloadBack"); // 0x8BE85C
extern uint32 startDownloadTime asm("startDownloadTime");
// 0x8BE754
extern downloadFileSt AmazonDownloadFilenames[12]
    asm("AmazonDownloadFilenames"); // 0x85DE00
extern uint8 TheText[] asm("TheText");   // 0xCA0888
extern uint8 RsGlobal[] asm("RsGlobal"); // 0xC9B320, quit +0x14

namespace {

extern "C" {
bool OSServiceAppCommand(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_");
uint32 OSTimeMS() asm("_Z9OS_TimeMSv");
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
// MenuScreen methods not declared in the minimal MobileMenu.h
// MenuScreen; the CRGBA argument travels by invisible
// reference, hence the pointer, and TextAlign as its int
// value (see header note).
void MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                              int32 align, int32 font,
                              CRGBA* colour, bool shadow,
                              CVector2D pos, CVector2D size,
                              bool wrap, int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
void MenuScreenDrawSlider(void* screen, CVector2D pos,
                          CVector2D end, float frac, bool drawNub,
                          uint8 alpha, bool unused)
    asm("_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb");
void MobileMenuProcessPending(void* self)
    asm("_ZN10MobileMenu14ProcessPendingEv");
} // extern "C"

// gMobileMenu's screenStack/pendingScreen are protected in
// MobileMenu.h; reach them through this overlay (offsets
// TERAMATI). This is MenuScreen::PushScreen(screen, false)
// inlined at the Render call site in the original.
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;  // 0x20
    uint32 stackNumEntries;  // 0x24
    MenuScreen** stackData;  // 0x28
    MenuScreen* pendingScreen; // 0x30
};

void PushPending(MenuScreen* screen) {
    RawMobileMenuStack& menu =
        *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
    if (menu.stackNumEntries != 0)
        screen->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
    if (menu.pendingScreen)
        MobileMenuProcessPending(&gMobileMenu);
    menu.pendingScreen = screen;
}

} // namespace

// 0x357C94
DownloadScreen::DownloadScreen()
    : CharSelectScreen("MOB_DNL", true) {
    askedForRetry = 0;
    DownloadFileCount = 12;
    TotalDownloadSizeMB = 0;
    TotalDownloadPayloadMB = 0;
    TotalSizeDownloadedMB = 0;
    for (int32 i = 0; i < DownloadFileCount; i++) {
        // Buffer is 0x40 bytes on the original stack frame
        // (INFERENSI); sprintf is unbounded there too.
        char buf[64];
        std::sprintf(buf, "%s;%d", AmazonDownloadFilenames[i].name,
                     static_cast<int32>(
                         AmazonDownloadFilenames[i].size));
        if (OSServiceAppCommand("IsDownloaded", buf))
            AmazonDownloadFilenames[i].isDownloaded = true;
        uint32 sizeMB =
            (AmazonDownloadFilenames[i].size >> 20) + 1;
        TotalDownloadPayloadMB += sizeMB;
        if (!AmazonDownloadFilenames[i].isDownloaded) {
            needsAmazonDownload = true;
            TotalDownloadSizeMB += sizeMB;
        } else {
            TotalSizeDownloadedMB += sizeMB;
        }
    }
    curPercent = 0;
}

// 0x366ED0
void DownloadScreen::RetryDownload(void* data) {
    static_cast<DownloadScreen*>(data)->askedForRetry = 0;
    CurrentDownloadingError = 0;
    startDownloadTime = OSTimeMS();
}

// 0x366F00
void DownloadScreen::CancelDownload(void*) {
    *reinterpret_cast<int32*>(RsGlobal + 0x14) = 1;
}

// 0x366EBC
void DownloadScreen::OnBack() {
    *reinterpret_cast<int32*>(RsGlobal + 0x14) = 1;
}

// 0x366C30
void DownloadScreen::Render(int arg) {
    IsDownloadBack = true;
    CharSelectScreen::Render(arg);
    IsDownloadBack = false;
    CRGBA colour(240, 240, 240, 255);
    float left = GetMenuLeft();
    float right = GetMenuRight();
    float width = right - GetMenuLeft();
    GxtChar* title = CTextGet(TheText, "FES_WP8");
    MenuScreenDrawTextDirect(this, title, 0, 1, &colour, true,
                             CVector2D(left, 80.0f),
                             CVector2D(width, 23.0f), true,
                             nullptr);
    float sliderLeft = GetMenuLeft();
    float sliderRight = GetMenuRight();
    MenuScreenDrawSlider(this, CVector2D(sliderLeft, 300.0f),
                         CVector2D(sliderRight, 330.0f),
                         curPercent * 0.01f, false, 255, false);
    int32 error = CurrentDownloadingError;
    if (error == 0 || askedForRetry != 0)
        return;
    askedForRetry = 1;
    PushPending(new YesNoScreen(
        "FES_DLE", error == 4 ? "FES_R81" : "FES_RTY",
        &RetryDownload, this, &CancelDownload, false));
}
