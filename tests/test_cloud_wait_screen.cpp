// Host tests for CloudWaitScreen
// (source/game/HUD/CloudWaitScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_cloud_wait_screen.cpp
//       source/game/HUD/CloudWaitScreen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -Wl,--allow-multiple-definition
//       -o /tmp/test_cloud_wait_screen
// Stubs for already-reversed symbols (MenuScreen,
// SelectScreen, CharSelectScreen, CRGBA, CText::Get,
// MenuScreen::DrawTextDirect, MobileMenu::RemoveTopScreen/
// ProcessPending) are weak, out-of-line and come first;
// the not-yet-reversed ConfirmationScreen/OkScreen bases,
// OS_TimeAccurate, GetCloudUploadResult (undefined import)
// and CloudWaitScreen::SaveDone (library-scope ledger row,
// not reversed in this TU) are strong test doubles. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/CloudWaitScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static float menuLeft = 245.0f;
static int cntGetMenuLeft = 0;
static MenuScreen* prevSelf = nullptr;
static MenuScreen* prevArg = nullptr;
static int32 cloudResult = 0;
static int cntCloudResult = 0;
static double nowValue = 100.0;
static int cntNow = 0;
static int cntDoneFunc = 0;

struct TextCall {
    void* self;
    std::string tag;
    int32 align, font;
    CRGBA colour;
    bool shadow, wrap;
    CVector2D pos, size;
    bool numLinesNull;
} textCalls[4];
static int cntText = 0;

static void Reset() {
    log_.clear();
    cntText = 0;
    cntGetMenuLeft = 0;
    cntCloudResult = 0;
    cntNow = 0;
    prevSelf = nullptr;
    prevArg = nullptr;
}

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen* prev) {
    prevSelf = this;
    prevArg = prev;
    log_ += "setPrev;";
}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

WEAK SelectScreen::~SelectScreen() {
    log_ += "selectDtor;";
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
WEAK float SelectScreen::GetMenuRight() { return 0.0f; }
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

// CharSelectScreen base (reversed): weak definitions.
WEAK CharSelectScreen::CharSelectScreen(const char* title,
                                        bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {}
WEAK CharSelectScreen::~CharSelectScreen() {}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int arg) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "charRender%d;", arg);
    log_ += buf;
}
WEAK float CharSelectScreen::GetMenuLeft() {
    cntGetMenuLeft++;
    return menuLeft;
}

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
static GxtChar textBuf[64];
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char* tag)) {
    // Encode the tag in the returned buffer for the checks.
    std::snprintf(reinterpret_cast<char*>(textBuf),
                  sizeof(textBuf), "%s", tag);
    return textBuf;
}
WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void* self, GxtChar* text, int32 align, int32 font,
      CRGBA colour, bool shadow, CVector2D pos, CVector2D size,
      bool wrap, int32* numLines)) {
    TextCall& call = textCalls[cntText++];
    call.self = self;
    call.tag = reinterpret_cast<char*>(text);
    call.align = align;
    call.font = font;
    call.colour = colour;
    call.shadow = shadow;
    call.wrap = wrap;
    call.pos = pos;
    call.size = size;
    call.numLinesNull = numLines == nullptr;
    return CVector2D(0.0f, 0.0f);
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb",
     (void*, bool onlyTop, bool keep)) {
    log_ += onlyTop ? "removeTop1/" : "removeTop0/";
    log_ += keep ? "1;" : "0;";
}
WEXT(void, MobileMenuProcessPending,
     "_ZN10MobileMenu14ProcessPendingEv", (void*)) {
    log_ += "processPending;";
}

// ---- globals (strong data) -------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubTheText[16] asm("TheText");
int32 stubGameToSKip asm("GameToSKip");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
// ConfirmationScreen Render/GetStartY + OkScreen base
// doubles (~ConfirmationScreen/vtable/typeinfo come from
// ConfirmationScreen.cpp since batch23/24).
void ConfirmationScreen::Render(int) { log_ += "confirmRender;"; }
float ConfirmationScreen::GetStartY() { return 140.0f; }
OkScreen::~OkScreen() {}
void OkScreen::OkFunc(SelectScreen*, int32) { log_ += "okFunc;"; }

// OS_TimeAccurate (library scope, unmapped). Declared in
// SaveScreen.h; also stamps the inline ctor.
double OS_TimeAccurate() {
    cntNow++;
    log_ += "now;";
    return nowValue;
}

extern "C" int32 GetCloudUploadResult() {
    cntCloudResult++;
    log_ += "cloud;";
    return cloudResult;
}

// CloudWaitScreen::SaveDone (library-scope ledger row, not
// reversed here): inert double, only its address is used.
extern "C" void CloudWaitSaveDoneStub(void*)
    asm("_ZN15CloudWaitScreen8SaveDoneEPv");
extern "C" void CloudWaitSaveDoneStub(void*) {
    log_ += "saveDone;";
}

// ---- probes / helpers ------------------------------------------------------
struct CloudProbe : CloudWaitScreen {
    using ConfirmationScreen::subtitle;
    using MenuScreen::hasBack;
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using CloudWaitScreen::doneData;
    using CloudWaitScreen::doneFunc;
    using CloudWaitScreen::startTime;
};
struct OkProbe : OkScreen {
    using ConfirmationScreen::subtitle;
    using MenuScreen::hasBack;
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using OkScreen::okData;
    using OkScreen::okFunc;
    using OkScreen::OkFunc;
};
struct RawMenu {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;
    uint32 stackNumEntries;
    MenuScreen** stackData;
    MenuScreen* pendingScreen;
};
static RawMenu& Raw() {
    return *reinterpret_cast<RawMenu*>(stubMobileMenu);
}
static void SetStack(MenuScreen** data, uint32 num) {
    Raw().stackNumAlloced = num;
    Raw().stackNumEntries = num;
    Raw().stackData = data;
    Raw().pendingScreen = nullptr;
}
static void DoneCb(void*) { cntDoneFunc++; }

// Check the pending OkScreen pushed by Render, then delete
// it and clear the pending slot.
static void CheckPendingOk(const char* expectSubtitle) {
    MenuScreen* pending = Raw().pendingScreen;
    CHECK(pending != nullptr);
    if (!pending)
        return;
    OkProbe* ok = static_cast<OkProbe*>(pending);
    CHECK(std::strcmp(ok->titleTag, "FET_SG") == 0);
    CHECK(std::strcmp(ok->subtitle, expectSubtitle) == 0);
    // Hard-wired callback, nullptr data (doneFunc ignored).
    CHECK(ok->okFunc == &CloudWaitSaveDoneStub);
    CHECK(ok->okData == nullptr);
    CHECK(ok->hasBack == true);
    CHECK(ok->items.numEntries == 1);
    SelectScreen::ActionSelection* item =
        static_cast<SelectScreen::ActionSelection*>(
            ok->items.dataPtr[0]);
    CHECK(std::strcmp(item->tag, "FEM_OK") == 0);
    CHECK(item->OnSelect == &OkProbe::OkFunc);
    CHECK(item->data == 0);
    Raw().pendingScreen = nullptr;
    delete pending;
}

int main() {
    // Ctor (inline, reused): no back, no items, startTime
    // stamped from OS_TimeAccurate.
    Reset();
    nowValue = 100.0;
    int marker = 0;
    CloudWaitScreen* screen = new CloudWaitScreen(
        "FET_SG", "FESZ_WR", DoneCb, &marker);
    CloudProbe* probe = static_cast<CloudProbe*>(screen);
    CHECK(cntNow == 1);
    CHECK(std::strcmp(probe->titleTag, "FET_SG") == 0);
    CHECK(std::strcmp(probe->subtitle, "FESZ_WR") == 0);
    CHECK(probe->doneFunc == DoneCb);
    CHECK(probe->doneData == &marker);
    CHECK(probe->startTime == 100.0);
    CHECK(probe->hasBack == false);
    CHECK(probe->items.numEntries == 0);

    MenuScreen* other = new CloudWaitScreen("T", "S", nullptr,
                                            nullptr);
    MenuScreen* stackData[2] = {other, screen};

    // Still waiting at exactly startTime + 20: subtitle
    // draw only, no pop, no pending screen.
    SetStack(stackData, 2);
    Reset();
    cloudResult = 0;
    nowValue = 120.0;
    screen->Render(7);
    CHECK(log_ == "charRender7;cloud;now;");
    CHECK(cntText == 1);
    CHECK(textCalls[0].self == screen);
    CHECK(textCalls[0].tag == "FESZ_WR");
    CHECK(textCalls[0].align == 0 && textCalls[0].font == 1);
    CHECK(textCalls[0].colour.r == 240 &&
          textCalls[0].colour.g == 240 &&
          textCalls[0].colour.b == 240 &&
          textCalls[0].colour.a == 255);
    CHECK(textCalls[0].shadow && textCalls[0].wrap);
    CHECK_F(textCalls[0].pos.x, 245.0f);
    CHECK_F(textCalls[0].pos.y, 70.0f);
    CHECK_F(textCalls[0].size.x, 385.0f); // 630 - 245
    CHECK_F(textCalls[0].size.y, 18.0f);
    CHECK(textCalls[0].numLinesNull);
    CHECK(cntGetMenuLeft == 2);
    CHECK(Raw().pendingScreen == nullptr);

    // Timeout strictly after 20 s: pop (link previous +
    // RemoveTopScreen(false, false)), then pending failure
    // OkScreen linked to the stack top. A pre-existing
    // pending screen is processed first.
    SetStack(stackData, 2);
    Raw().pendingScreen = other; // dummy, not deleted here
    Reset();
    cloudResult = 0;
    nowValue = 120.001;
    screen->Render(0);
    CHECK(log_ ==
          "charRender0;cloud;now;setPrev;removeTop0/0;setPrev;"
          "processPending;");
    CHECK(prevArg == screen); // push link: ok -> stack top
    CHECK(prevSelf == Raw().pendingScreen);
    CheckPendingOk("FES_SVF");
    CHECK(cntDoneFunc == 0);

    // Result 1: success OkScreen, clock never consulted
    // even long past the timeout.
    SetStack(stackData, 2);
    Reset();
    cloudResult = 1;
    nowValue = 100000.0;
    screen->Render(3);
    CHECK(log_ == "charRender3;cloud;setPrev;removeTop0/0;"
                  "setPrev;");
    CHECK(cntNow == 0);
    CheckPendingOk("FES_SSC");
    CHECK(cntDoneFunc == 0);

    // Other non-zero result: failure OkScreen, no clock.
    // Empty stack: no SetPreviousScreen on pop or push.
    SetStack(nullptr, 0);
    Reset();
    cloudResult = 2;
    screen->Render(0);
    CHECK(log_ == "charRender0;cloud;removeTop0/0;");
    CHECK(cntNow == 0);
    CheckPendingOk("FES_SVF");

    SetStack(nullptr, 0);
    Reset();
    cloudResult = -1;
    screen->Render(0);
    CHECK(log_ == "charRender0;cloud;removeTop0/0;");
    CheckPendingOk("FES_SVF");

    // NaN startTime with result 0 falls through to the
    // timeout/failure path (quirk).
    SetStack(nullptr, 0);
    Reset();
    cloudResult = 0;
    nowValue = 100.0;
    probe->startTime =
        std::numeric_limits<double>::quiet_NaN();
    screen->Render(0);
    CHECK(log_ == "charRender0;cloud;now;removeTop0/0;");
    CheckPendingOk("FES_SVF");
    CHECK(cntDoneFunc == 0);

    // Destructor runs SelectScreen's (items freed there).
    Reset();
    delete other;
    CHECK(log_ == "selectDtor;");
    delete screen;

    if (failures == 0)
        std::printf("test_cloud_wait_screen: OK\n");
    return failures ? 1 : 0;
}
