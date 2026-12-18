// Host tests for YesNoScreen
// (source/game/HUD/YesNoScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_yes_no_screen.cpp
//       source/game/HUD/YesNoScreen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -Wl,--allow-multiple-definition
//       -o /tmp/test_yes_no_screen
// Stubs for already-reversed symbols (MenuScreen,
// SelectScreen, CharSelectScreen, CRGBA, CText::Get, CHID,
// MobileMenu::RemoveTopScreen) are weak, out-of-line and
// come first; the not-yet-reversed ConfirmationScreen base
// and CachePlayerControls are strong test doubles. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/YesNoScreen.h"

#include <cmath>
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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static bool hidImplements = false;
static int32 hidInputType = 0;
static RwTexture helpTex;
static RwTexture* helpSpriteSlot = &helpTex;
static bool helpSpriteNull = false;
static float menuLeft = 245.0f;
static int cntGetMenuLeft = 0;
static MenuScreen* prevSelf = nullptr;
static MenuScreen* prevArg = nullptr;

struct TextCall {
    std::string tag;
    int32 align, font;
    CRGBA colour;
    bool shadow, wrap;
    CVector2D pos, size;
    bool numLinesNull;
} textCalls[8];
static int cntText = 0;
static CVector2D textReturn(500.0f, 620.0f);

struct SpriteCall {
    RwTexture* tex;
    CRGBA colour;
    CVector2D a, b, uvA, uvB;
} spriteCalls[4];
static int cntSprite = 0;

static void Reset() {
    log_.clear();
    cntText = 0;
    cntSprite = 0;
    cntGetMenuLeft = 0;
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
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 mapping)) {
    log_ += "impl" + std::to_string(mapping) + ";";
    return hidImplements;
}
WEXT(int32, CHIDGetInputType, "_ZN4CHID12GetInputTypeEv", ()) {
    log_ += "inputType;";
    return hidInputType;
}
WEXT(RwTexture**, CHIDGetHelpSprite,
     "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_",
     (const char* name, int32 mapping, CVector2D* uvA,
      CVector2D* uvB)) {
    log_ += "helpSprite;";
    CHECK(name == nullptr);
    CHECK(mapping == 64);
    CHECK_F(uvA->x, 0.0f);
    CHECK_F(uvA->y, 0.0f);
    CHECK_F(uvB->x, 1.0f);
    CHECK_F(uvB->y, 1.0f);
    uvA->x = 0.25f;
    uvA->y = 0.5f;
    uvB->x = 0.75f;
    uvB->y = 1.0f;
    return helpSpriteNull ? nullptr : &helpSpriteSlot;
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb",
     (void*, bool onlyTop, bool keep)) {
    log_ += onlyTop ? "removeTop1/" : "removeTop0/";
    log_ += keep ? "1;" : "0;";
}
WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void*, GxtChar* text, int32 align, int32 font, CRGBA colour,
      bool shadow, CVector2D pos, CVector2D size, bool wrap,
      int32* numLines)) {
    TextCall& call = textCalls[cntText++];
    call.tag = reinterpret_cast<char*>(text);
    call.align = align;
    call.font = font;
    call.colour = colour;
    call.shadow = shadow;
    call.wrap = wrap;
    call.pos = pos;
    call.size = size;
    call.numLinesNull = numLines == nullptr;
    return textReturn;
}
WEXT(void, MenuScreenDrawSprite,
     "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2D"
     "S3_S3_S3_",
     (void*, RwTexture* tex, CRGBA colour, CVector2D a, CVector2D b,
      CVector2D uvA, CVector2D uvB)) {
    SpriteCall& call = spriteCalls[cntSprite++];
    call.tex = tex;
    call.colour = colour;
    call.a = a;
    call.b = b;
    call.uvA = uvA;
    call.uvB = uvB;
}

// ---- globals (strong data) -------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubTheText[16] asm("TheText");
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
// ConfirmationScreen base Render/GetStartY doubles
// (log/140.0f; ~ConfirmationScreen/vtable/typeinfo come
// from ConfirmationScreen.cpp since batch23/24).
void ConfirmationScreen::Render(int) { log_ += "confirmRender;"; }
float ConfirmationScreen::GetStartY() { return 140.0f; }

void CachePlayerControls() { log_ += "cache;"; }

// ---- probes / helpers ------------------------------------------------------
struct YesNoProbe : YesNoScreen {
    using ConfirmationScreen::subtitle;
    using MenuScreen::hasBack;
    using SelectScreen::items;
    using SelectScreen::titleTag;
    using YesNoScreen::noFunc;
    using YesNoScreen::yesData;
    using YesNoScreen::yesFunc;
    // NoFunc/YesFunc are protected in the reused definition.
    using YesNoScreen::NoFunc;
    using YesNoScreen::YesFunc;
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
static void* yesDataSeen = nullptr;
static void* noDataSeen = reinterpret_cast<void*>(1);
static void YesCb(void* data) {
    yesDataSeen = data;
    log_ += "yesCb;";
}
static void NoCb(void* data) {
    noDataSeen = data;
    log_ += "noCb;";
}

int main() {
    // RsGlobal: 1920x1080.
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = 1920;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = 1080;

    // Ctor (inline, reused): cache, FEM_NO then FEM_YES.
    Reset();
    int marker = 0;
    YesNoScreen* screen =
        new YesNoScreen("FET_LG", "FESZ_QL", YesCb, &marker, NoCb,
                        false);
    YesNoProbe* probe = static_cast<YesNoProbe*>(screen);
    CHECK(log_ == "cache;");
    CHECK(std::strcmp(probe->titleTag, "FET_LG") == 0);
    CHECK(std::strcmp(probe->subtitle, "FESZ_QL") == 0);
    CHECK(probe->yesFunc == YesCb);
    CHECK(probe->yesData == &marker);
    CHECK(probe->noFunc == NoCb);
    CHECK(probe->hasBack == false);
    CHECK(probe->items.numEntries == 2);
    SelectScreen::ActionSelection* noItem =
        static_cast<SelectScreen::ActionSelection*>(
            probe->items.dataPtr[0]);
    SelectScreen::ActionSelection* yesItem =
        static_cast<SelectScreen::ActionSelection*>(
            probe->items.dataPtr[1]);
    CHECK(std::strcmp(noItem->tag, "FEM_NO") == 0);
    CHECK(std::strcmp(yesItem->tag, "FEM_YES") == 0);
    CHECK(noItem->data == 0 && yesItem->data == 0);

    // Render, hasBack=false but CHID does not implement 64:
    // subtitle only, GetMenuLeft called twice.
    Reset();
    hidImplements = false;
    hidInputType = 1;
    screen->Render(7);
    CHECK(log_ == "charRender7;impl64;");
    CHECK(cntText == 1);
    CHECK(textCalls[0].tag == "FESZ_QL");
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
    CHECK(cntSprite == 0);

    // Render with help: implements + input type 1.
    Reset();
    hidImplements = true;
    hidInputType = 1;
    helpSpriteNull = false;
    screen->Render(0);
    CHECK(log_ == "charRender0;impl64;inputType;helpSprite;");
    CHECK(cntText == 2);
    CHECK(textCalls[1].tag == "FEH_SEL");
    CHECK(textCalls[1].align == 2 && textCalls[1].font == 0);
    CHECK(textCalls[1].colour.r == 255 &&
          textCalls[1].colour.a == 255);
    CHECK(textCalls[1].shadow && !textCalls[1].wrap);
    // ((1920-12.5)*480 - 1920*240)/1080 + 320 - 120
    CHECK_F(textCalls[1].pos.x, 621.111f);
    CHECK_F(textCalls[1].pos.y, 431.0f);
    CHECK_F(textCalls[1].size.x, 120.0f);
    CHECK_F(textCalls[1].size.y, 27.0f);
    CHECK(cntSprite == 1);
    CHECK(spriteCalls[0].tex == &helpTex);
    // Anchored to DrawTextDirect return.x (500), not posX.
    CHECK_F(spriteCalls[0].a.x, 475.0f);
    CHECK_F(spriteCalls[0].a.y, 436.0f);
    CHECK_F(spriteCalls[0].b.x, 495.0f);
    CHECK_F(spriteCalls[0].b.y, 456.0f);
    CHECK_F(spriteCalls[0].uvA.x, 0.25f);
    CHECK_F(spriteCalls[0].uvA.y, 0.5f);
    CHECK_F(spriteCalls[0].uvB.x, 0.75f);
    CHECK_F(spriteCalls[0].uvB.y, 1.0f);

    // Help sprite null: no sprite draw.
    Reset();
    helpSpriteNull = true;
    screen->Render(0);
    CHECK(cntText == 2 && cntSprite == 0);

    // Input type != 1: no help.
    Reset();
    helpSpriteNull = false;
    hidInputType = 2;
    screen->Render(0);
    CHECK(log_ == "charRender0;impl64;inputType;");
    CHECK(cntText == 1 && cntSprite == 0);

    // hasBack=true: help skipped without touching CHID.
    YesNoScreen* backScreen =
        new YesNoScreen("T", "S", YesCb, nullptr, nullptr, true);
    Reset();
    hidInputType = 1;
    backScreen->Render(3);
    CHECK(log_ == "charRender3;");
    CHECK(cntText == 1 && textCalls[0].tag == "S");

    // YesFunc: pop (link previous + RemoveTopScreen(false,
    // false)) before the callback, yesData passed through.
    MenuScreen* stackData[2] = {backScreen, screen};
    SetStack(stackData, 2);
    Reset();
    yesDataSeen = nullptr;
    YesNoProbe::YesFunc(screen, 99);
    CHECK(log_ == "setPrev;removeTop0/0;yesCb;");
    CHECK(prevSelf == backScreen);
    CHECK(prevArg == screen);
    CHECK(yesDataSeen == &marker);

    // NoFunc: same pop, callback gets nullptr.
    Reset();
    noDataSeen = reinterpret_cast<void*>(1);
    YesNoProbe::NoFunc(screen, 99);
    CHECK(log_ == "setPrev;removeTop0/0;noCb;");
    CHECK(noDataSeen == nullptr);

    // NoFunc with null noFunc: pop only, no crash (quirk
    // asymmetry vs YesFunc, which would deref null).
    SetStack(stackData, 1);
    Reset();
    YesNoProbe::NoFunc(backScreen, 0);
    CHECK(log_ == "removeTop0/0;");

    // Empty stack: no SetPreviousScreen, still removes.
    SetStack(nullptr, 0);
    Reset();
    YesNoProbe::YesFunc(screen, 0);
    CHECK(log_ == "removeTop0/0;yesCb;");

    // Destructor runs SelectScreen's (items freed there).
    Reset();
    delete backScreen;
    CHECK(log_ == "selectDtor;");
    delete screen;

    if (failures == 0)
        std::printf("test_yes_no_screen: OK\n");
    return failures ? 1 : 0;
}
