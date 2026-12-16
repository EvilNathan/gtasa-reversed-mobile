// Host tests for DownloadScreen
// (source/game/HUD/DownloadScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_download_screen.cpp
//       source/game/HUD/DownloadScreen.cpp
//       -o /tmp/test_download_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// MobileMenu::ProcessPending, MenuScreen::DrawTextDirect /
// DrawSlider, CText::Get, CRGBA) are weak and come first,
// out-of-line; the not-yet-reversed bases (CharSelectScreen,
// SaveSelectScreen, ConfirmationScreen, YesNoScreen,
// OkScreen) and the remaining externals are strong test
// doubles (several have weak inert stubs in
// collision_stubs.cpp). No libc/std/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/DownloadScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static MenuScreen* prevScreenArg = nullptr;
static MenuScreen* prevScreenSelf = nullptr;
static bool serviceResult[12] = {};
static int serviceCalls = 0;
static uint32 stubTimeMS = 0;
static float menuLeftSeq[8] = {};
static int menuLeftCalls = 0;
static int charRenderArg = -1;
static bool charRenderIsBack = false;
struct DrawTextRec {
    void* screen;
    int32 align;
    int32 font;
    CRGBA colour;
    bool shadow;
    CVector2D pos;
    CVector2D size;
    bool wrap;
    int32* numLines;
};
static DrawTextRec drawTextRec;
static int drawTextCalls = 0;
struct DrawSliderRec {
    void* screen;
    CVector2D pos;
    CVector2D end;
    float frac;
    bool drawNub;
    uint8 alpha;
    bool unused;
};
static DrawSliderRec drawSliderRec;
static int drawSliderCalls = 0;
static GxtChar stubGxt[4] = {1, 2, 3, 0};

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(void, MobileMenuProcessPending,
     "_ZN10MobileMenu14ProcessPendingEv", (void* self)) {
    log_ += "processPending;";
    // Simulate the real one consuming the pending screen.
    *reinterpret_cast<MenuScreen**>(
        static_cast<uint8*>(self) + 0x30) = nullptr;
}
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char* tag)) {
    log_ += "text:";
    log_ += tag;
    log_ += ";";
    return stubGxt;
}
WEXT(void, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void* screen, GxtChar* text, int32 align, int32 font,
      CRGBA* colour, bool shadow, CVector2D pos, CVector2D size,
      bool wrap, int32* numLines)) {
    CHECK(text == stubGxt);
    drawTextRec = {screen, align, font, *colour, shadow,
                   pos,    size,  wrap, numLines};
    drawTextCalls++;
    log_ += "drawText;";
}
WEXT(void, MenuScreenDrawSlider,
     "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb",
     (void* screen, CVector2D pos, CVector2D end, float frac,
      bool drawNub, uint8 alpha, bool unused)) {
    drawSliderRec = {screen, pos, end, frac, drawNub, alpha,
                     unused};
    drawSliderCalls++;
    log_ += "drawSlider;";
}

// CRGBA (reversed/inlined): weak definitions.
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

// MenuScreen base (reversed): weak definitions.
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen* prev) {
    prevScreenSelf = this;
    prevScreenArg = prev;
    log_ += "setPrev;";
}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

// SelectScreen base (reversed): weak definitions.
WEAK SelectScreen::~SelectScreen() {
    for (uint32 i = 0; i < items.numEntries; i++)
        delete items.dataPtr[i];
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
}
WEAK void SelectScreen::AddItem(MenuSelection* item) {
    if (items.numAlloced < items.numEntries + 1) {
        uint32 newCap = 4 * (items.numEntries + 1) / 3 + 3;
        MenuSelection** newData = static_cast<MenuSelection**>(
            std::malloc(newCap * sizeof(MenuSelection*)));
        if (items.dataPtr) {
            std::memcpy(newData, items.dataPtr,
                        items.numEntries * sizeof(MenuSelection*));
            std::free(items.dataPtr);
        }
        items.numAlloced = newCap;
        items.dataPtr = newData;
    }
    items.dataPtr[items.numEntries++] = item;
}
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 640.0f; }
WEAK bool SelectScreen::LoopSelections() { return false; }
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 0.0f; }
WEAK float SelectScreen::GetYSize(int) { return 0.0f; }
WEAK float SelectScreen::GetEndY() { return 0.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*,
                                              CVector2D, CVector2D,
                                              float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() {
    return 0.0f;
}
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA();
}
WEAK GxtChar* SelectScreen::MenuSelection::GetTitle() {
    return nullptr;
}
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}
WEAK float SelectScreen::ActionSelection::GetTextPercent() {
    return 0.0f;
}
WEAK void SelectScreen::ActionSelection::HandleInput(SelectScreen*,
                                                     float) {}
WEAK void SelectScreen::SettingSelection::Render(SelectScreen*,
                                                 CVector2D, CVector2D,
                                                 float) {}
WEAK void SelectScreen::SettingSelection::HandleInput(SelectScreen*,
                                                      float) {}
WEAK void SelectScreen::SettingSelection::SetDefault() {}
WEAK void SelectScreen::SettingSelection::Deselected() {}

// ---- globals ---------------------------------------------------------------
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubTheText[16] asm("TheText");
alignas(16) uint8 stubRsGlobal[0x50] asm("RsGlobal");
int32 stubDownloadFileCount asm("DownloadFileCount");
uint32 stubTotalDownloadSizeMB asm("TotalDownloadSizeMB");
uint32 stubTotalDownloadPayloadMB asm("TotalDownloadPayloadMB");
uint32 stubTotalSizeDownloadedMB asm("TotalSizeDownloadedMB");
bool stubNeedsAmazonDownload asm("needsAmazonDownload");
int32 stubCurrentDownloadingError asm("CurrentDownloadingError");
bool stubIsDownloadBack asm("IsDownloadBack");
uint32 stubStartDownloadTime asm("startDownloadTime");
downloadFileSt stubAmazonFiles[12] asm("AmazonDownloadFilenames");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
// CharSelectScreen base.
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    log_ += "charCtor:";
    log_ += title;
    log_ += withBack ? "/1;" : "/0;";
}
CharSelectScreen::~CharSelectScreen() {}
void CharSelectScreen::Update(float) {}
void CharSelectScreen::Render(int arg) {
    charRenderArg = arg;
    charRenderIsBack = stubIsDownloadBack;
    log_ += "charRender;";
}
float CharSelectScreen::GetMenuLeft() {
    return menuLeftSeq[menuLeftCalls++];
}

// SaveSelectScreen base + SaveSelection (via LoadScreen.h).
SaveSelectScreen::~SaveSelectScreen() {}
void SaveSelectScreen::Render(int) {}
bool SaveSelectScreen::IsSaveLoadDeleteScreen() { return true; }
CRGBA SaveSelectScreen::SaveSelection::GetColor() {
    return CRGBA();
}
GxtChar* SaveSelectScreen::SaveSelection::GetTitle() {
    return nullptr;
}

// ConfirmationScreen / YesNoScreen / OkScreen (via LoadScreen.h).
ConfirmationScreen::~ConfirmationScreen() {}
void ConfirmationScreen::Render(int) {}
float ConfirmationScreen::GetStartY() { return 0.0f; }
YesNoScreen::~YesNoScreen() {}
void YesNoScreen::Render(int) {}
void YesNoScreen::NoFunc(SelectScreen*, int32) { log_ += "no;"; }
void YesNoScreen::YesFunc(SelectScreen*, int32) { log_ += "yes;"; }
OkScreen::~OkScreen() {}
void OkScreen::OkFunc(SelectScreen*, int32) { log_ += "ok;"; }

// Free-function externals.
void Menu_PopulateSaves(bool) {}
void CachePlayerControls() { log_ += "cache;"; }
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(bool, OSServiceAppCommand, "_Z20OS_ServiceAppCommandPKcS0_",
    (const char* cmd, const char* arg)) {
    log_ += "service:";
    log_ += cmd;
    log_ += ":";
    log_ += arg;
    log_ += ";";
    return serviceResult[serviceCalls++];
}
EXT(uint32, OSTimeMS, "_Z9OS_TimeMSv", ()) { return stubTimeMS; }

// ---- probes / helpers ------------------------------------------------------
struct DownloadProbe : DownloadScreen {
    using DownloadScreen::askedForRetry;
    using DownloadScreen::curPercent;
    using SelectScreen::items;
    using SelectScreen::titleTag;
};
struct YesNoProbe : YesNoScreen {
    using ConfirmationScreen::subtitle;
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using YesNoScreen::noFunc;
    using YesNoScreen::yesData;
    using YesNoScreen::yesFunc;
    using YesNoScreen::NoFunc;
    using YesNoScreen::YesFunc;
};
struct RawStack {
    uint8 pad00[0x20];
    uint32 numAlloced;
    uint32 numEntries;
    MenuScreen** data;
    MenuScreen* pending;
};
static RawStack& RawMenu() {
    return *reinterpret_cast<RawStack*>(stubMobileMenu);
}
static char nameBufs[12][16];

static void SetupFiles() {
    for (int i = 0; i < 12; i++) {
        std::snprintf(nameBufs[i], sizeof(nameBufs[i]),
                      "file%d.obb", i);
        stubAmazonFiles[i].name = nameBufs[i];
        stubAmazonFiles[i].size =
            static_cast<uint32>(i) << 20; // (i >> 20) + 1 = i+1 MB
        stubAmazonFiles[i].isDownloaded = false;
        stubAmazonFiles[i].percentDownloaded = 0;
        serviceResult[i] = (i % 2 == 0);
    }
    serviceCalls = 0;
}

int main() {
    // ---- ctor: totals, stale flag, needsAmazonDownload ----
    SetupFiles();
    stubAmazonFiles[1].isDownloaded = true; // stale, service says no
    stubNeedsAmazonDownload = false;
    stubDownloadFileCount = 99; // overwritten with 12
    log_.clear();
    DownloadScreen* screen = new DownloadScreen();
    DownloadProbe* probe = static_cast<DownloadProbe*>(screen);
    CHECK(log_.find("charCtor:MOB_DNL/1;") == 0);
    CHECK(std::strcmp(probe->titleTag, "MOB_DNL") == 0);
    CHECK(stubDownloadFileCount == 12);
    CHECK(serviceCalls == 12);
    CHECK(log_.find("service:IsDownloaded:file0.obb;0;") !=
          std::string::npos);
    CHECK(log_.find("service:IsDownloaded:file11.obb;11534336;") !=
          std::string::npos);
    // Payload 1+..+12 = 78; downloaded = even files (36) plus
    // stale file1 (2) = 38; remaining = 40.
    CHECK(stubTotalDownloadPayloadMB == 78);
    CHECK(stubTotalSizeDownloadedMB == 38);
    CHECK(stubTotalDownloadSizeMB == 40);
    CHECK(stubNeedsAmazonDownload);
    CHECK(stubAmazonFiles[1].isDownloaded);  // never cleared
    CHECK(!stubAmazonFiles[3].isDownloaded);
    CHECK(probe->curPercent == 0);
    CHECK(probe->askedForRetry == 0);

    // All downloaded: needsAmazonDownload is NOT cleared.
    SetupFiles();
    for (int i = 0; i < 12; i++)
        serviceResult[i] = true;
    stubNeedsAmazonDownload = true;
    DownloadScreen* screen2 = new DownloadScreen();
    CHECK(stubTotalSizeDownloadedMB == 78);
    CHECK(stubTotalDownloadSizeMB == 0);
    CHECK(stubNeedsAmazonDownload); // quirk kept
    delete screen2;

    // ---- Render without error ----
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    stubCurrentDownloadingError = 0;
    probe->SetPercentage(25);
    menuLeftSeq[0] = 20.0f; // title pos.x
    menuLeftSeq[1] = 30.0f; // title width = 640 - 30
    menuLeftSeq[2] = 40.0f; // slider pos.x
    menuLeftCalls = 0;
    log_.clear();
    screen->Render(7);
    CHECK(charRenderArg == 7);
    CHECK(charRenderIsBack);       // true during base Render
    CHECK(!stubIsDownloadBack);    // false after
    CHECK(menuLeftCalls == 3);
    CHECK(drawTextCalls == 1);
    CHECK(drawTextRec.screen == screen);
    CHECK(drawTextRec.align == 0);
    CHECK(drawTextRec.font == 1);
    CHECK(drawTextRec.colour.r == 240 &&
          drawTextRec.colour.g == 240 &&
          drawTextRec.colour.b == 240 &&
          drawTextRec.colour.a == 255);
    CHECK(drawTextRec.shadow);
    CHECK(drawTextRec.pos.x == 20.0f &&
          drawTextRec.pos.y == 80.0f);
    CHECK(drawTextRec.size.x == 610.0f &&
          drawTextRec.size.y == 23.0f);
    CHECK(drawTextRec.wrap);
    CHECK(drawTextRec.numLines == nullptr);
    CHECK(drawSliderCalls == 1);
    CHECK(drawSliderRec.pos.x == 40.0f &&
          drawSliderRec.pos.y == 300.0f);
    CHECK(drawSliderRec.end.x == 640.0f &&
          drawSliderRec.end.y == 330.0f);
    CHECK(drawSliderRec.frac == 0.25f);
    CHECK(!drawSliderRec.drawNub);
    CHECK(drawSliderRec.alpha == 255);
    CHECK(!drawSliderRec.unused);
    CHECK(log_.find("charRender;") < log_.find("text:FES_WP8;"));
    CHECK(log_.find("text:FES_WP8;") < log_.find("drawText;"));
    CHECK(log_.find("drawText;") < log_.find("drawSlider;"));
    CHECK(RawMenu().pending == nullptr);
    CHECK(probe->askedForRetry == 0);

    // ---- Render with error 4: retry prompt pushed pending ----
    static int sentinelTop;
    static int sentinelPending;
    static MenuScreen* stackArr[1];
    stackArr[0] =
        reinterpret_cast<MenuScreen*>(&sentinelTop);
    RawMenu().numEntries = 1;
    RawMenu().data = stackArr;
    RawMenu().pending =
        reinterpret_cast<MenuScreen*>(&sentinelPending);
    stubCurrentDownloadingError = 4;
    menuLeftCalls = 0;
    log_.clear();
    screen->Render(0);
    CHECK(probe->askedForRetry == 1);
    MenuScreen* pending = RawMenu().pending;
    CHECK(pending != nullptr);
    CHECK(pending != reinterpret_cast<MenuScreen*>(
                         &sentinelPending));
    YesNoProbe* yesNo = static_cast<YesNoProbe*>(
        static_cast<YesNoScreen*>(pending));
    CHECK(std::strcmp(yesNo->titleTag, "FES_DLE") == 0);
    CHECK(std::strcmp(yesNo->subtitle, "FES_R81") == 0);
    CHECK(yesNo->yesFunc == &DownloadScreen::RetryDownload);
    CHECK(yesNo->yesData == screen);
    CHECK(yesNo->noFunc == &DownloadScreen::CancelDownload);
    CHECK(yesNo->items.numEntries == 2);
    auto* item0 = static_cast<SelectScreen::ActionSelection*>(
        yesNo->items.dataPtr[0]);
    auto* item1 = static_cast<SelectScreen::ActionSelection*>(
        yesNo->items.dataPtr[1]);
    CHECK(std::strcmp(item0->tag, "FEM_NO") == 0);
    CHECK(item0->OnSelect == &YesNoProbe::NoFunc);
    CHECK(std::strcmp(item1->tag, "FEM_YES") == 0);
    CHECK(item1->OnSelect == &YesNoProbe::YesFunc);
    CHECK(prevScreenSelf == pending);
    CHECK(prevScreenArg ==
          reinterpret_cast<MenuScreen*>(&sentinelTop));
    CHECK(log_.find("cache;") < log_.find("setPrev;"));
    CHECK(log_.find("setPrev;") <
          log_.find("processPending;"));

    // Second Render while askedForRetry: no new prompt.
    menuLeftCalls = 0;
    screen->Render(0);
    CHECK(RawMenu().pending == pending);

    // ---- RetryDownload resets state and stamps the time ----
    stubTimeMS = 123456;
    stubStartDownloadTime = 0;
    DownloadScreen::RetryDownload(screen);
    CHECK(probe->askedForRetry == 0);
    CHECK(stubCurrentDownloadingError == 0);
    CHECK(stubStartDownloadTime == 123456);
    delete pending;
    RawMenu().pending = nullptr;

    // ---- Other errors use FES_RTY ----
    stubCurrentDownloadingError = 7;
    menuLeftCalls = 0;
    screen->Render(0);
    CHECK(probe->askedForRetry == 1);
    pending = RawMenu().pending;
    CHECK(pending != nullptr);
    yesNo = static_cast<YesNoProbe*>(
        static_cast<YesNoScreen*>(pending));
    CHECK(std::strcmp(yesNo->subtitle, "FES_RTY") == 0);
    delete pending;
    RawMenu().pending = nullptr;
    RawMenu().numEntries = 0;

    // ---- OnBack / CancelDownload both quit ----
    *reinterpret_cast<int32*>(stubRsGlobal + 0x14) = 0;
    screen->OnBack();
    CHECK(*reinterpret_cast<int32*>(stubRsGlobal + 0x14) == 1);
    *reinterpret_cast<int32*>(stubRsGlobal + 0x14) = 0;
    DownloadScreen::CancelDownload(nullptr);
    CHECK(*reinterpret_cast<int32*>(stubRsGlobal + 0x14) == 1);

    delete screen;
    if (failures == 0)
        std::printf("all download_screen tests passed\n");
    return failures ? 1 : 0;
}
