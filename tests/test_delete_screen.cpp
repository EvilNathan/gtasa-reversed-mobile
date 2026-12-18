// Host tests for DeleteScreen
// (source/game/HUD/DeleteScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_delete_screen.cpp
//       source/game/HUD/DeleteScreen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -Wl,--allow-multiple-definition
//       -o /tmp/test_delete_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CharSelectScreen, SaveSelectScreen, CHID,
// MobileMenu::ProcessPending,
// CAudioEngine::ReportFrontendAudioEvent, CRGBA) are weak and
// come first, out-of-line; the not-yet-reversed bases
// (ConfirmationScreen, YesNoScreen, weak inert stubs in
// collision_stubs.cpp) and the remaining externals
// (Menu_PopulateSaves, CachePlayerControls,
// NeedsAmazonDownload, Menu_DeleteSlot) are strong test
// doubles. No libc/std/new/delete/vtable/typeinfo stubs, and
// no vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/DeleteScreen.h"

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
static bool hidImplements = false;
static bool hidReleased = false;
static bool needsAmazon = true;
static bool deleteSlotResult = true;
static MenuScreen* prevScreenArg = nullptr;
static MenuScreen* prevScreenSelf = nullptr;

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 mapping)) {
    log_ += "impl" + std::to_string(mapping) + ";";
    return hidImplements;
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
     (int32 mapping)) {
    log_ += "rel" + std::to_string(mapping) + ";";
    return hidReleased;
}
WEXT(void, CAudioReport,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float a, float b)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "audio%d/%.1f/%.1f;", event,
                  static_cast<double>(a), static_cast<double>(b));
    log_ += buf;
}
WEXT(void, MobileMenuProcessPending,
     "_ZN10MobileMenu14ProcessPendingEv", (void*)) {
    log_ += "processPending;";
}

// CRGBA (reversed/inlined): weak definitions.
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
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

// CharSelectScreen / SaveSelectScreen bases (reversed): weak
// definitions.
WEAK CharSelectScreen::CharSelectScreen(const char* title,
                                        bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    log_ += "charCtor:";
    log_ += title;
    log_ += withBack ? "/1;" : "/0;";
}
WEAK CharSelectScreen::~CharSelectScreen() {}
WEAK void CharSelectScreen::Update(float) {}
WEAK void CharSelectScreen::Render(int) {}
WEAK float CharSelectScreen::GetMenuLeft() { return 0.0f; }
WEAK SaveSelectScreen::~SaveSelectScreen() {}
WEAK void SaveSelectScreen::Render(int) {}
WEAK bool SaveSelectScreen::IsSaveLoadDeleteScreen() {
    return true;
}
WEAK CRGBA SaveSelectScreen::SaveSelection::GetColor() {
    return CRGBA();
}
WEAK GxtChar* SaveSelectScreen::SaveSelection::GetTitle() {
    return nullptr;
}

// ---- globals (strong data) -------------------------------------------------
// Inert weak doubles for ConfirmationScreen.cpp's Render
// references (batch24: that TU is now linked for
// ~ConfirmationScreen/vtable/typeinfo; its Render is
// shadowed by the strong double in this file, never runs).
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char*)) { return nullptr; }
WEXT(CVector2D, MenuScreenDrawTextDirect,
     "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
     "9CVector2DS3_bPi",
     (void*, GxtChar*, int32, int32, CRGBA, bool, CVector2D,
      CVector2D, bool, int32*)) { return CVector2D(); }
alignas(16) uint8 stubTheText[16] asm("TheText");
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
alignas(16) uint8 stubAudioEngine[16] asm("AudioEngine");
int32 stubLastDevice asm("lastDevice");
int32 stubGameToSkip asm("GameToSKip");
uint8 stubUseCloudSaves asm("UseCloudSaves");
int32 stubMsSlots[9] asm("_ZN19CGenericGameStorage8ms_SlotsE");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
// ConfirmationScreen Render/GetStartY + YesNoScreen
// (strong doubles; ~ConfirmationScreen/vtable/typeinfo
// come from ConfirmationScreen.cpp since batch23/24).
void ConfirmationScreen::Render(int) {}
float ConfirmationScreen::GetStartY() { return 0.0f; }
YesNoScreen::~YesNoScreen() {}
void YesNoScreen::Render(int) {}
void YesNoScreen::NoFunc(SelectScreen*, int32) { log_ += "no;"; }
void YesNoScreen::YesFunc(SelectScreen*, int32) { log_ += "yes;"; }

// Free-function externals (declared in LoadScreen.h where the
// inline ctors need them; the rest via asm labels).
void Menu_PopulateSaves(bool a) {
    log_ += a ? "populate1;" : "populate0;";
}
void CachePlayerControls() { log_ += "cache;"; }
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(bool, NeedsAmazonDownload, "_Z19NeedsAmazonDownloadv", ()) {
    return needsAmazon;
}
EXT(bool, MenuDeleteSlot, "_Z15Menu_DeleteSloti", (int32 slot)) {
    log_ += "deleteSlot" + std::to_string(slot) + ";";
    return deleteSlotResult;
}

// ---- probes / helpers ------------------------------------------------------
struct DeleteProbe : DeleteScreen {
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
static MobileMenu& Menu() {
    return *reinterpret_cast<MobileMenu*>(stubMobileMenu);
}
struct DummyScreen : MenuScreen {
    DummyScreen() : MenuScreen(false) {}
    ~DummyScreen() override { log_ += "dummyDtor;"; }
    void Render(int) override {}
};

static void Reset() {
    log_.clear();
    hidImplements = hidReleased = false;
    needsAmazon = true;
    deleteSlotResult = true;
    prevScreenArg = prevScreenSelf = nullptr;
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    stubLastDevice = 0;
    stubGameToSkip = 0;
    stubUseCloudSaves = 0;
    std::memset(stubMsSlots, 0, sizeof(stubMsSlots));
}
static bool LogHas(const char* s) {
    return log_.find(s) != std::string::npos;
}
using Selection = DeleteScreen::DeleteScreenSelection;
static Selection* ItemAt(MenuScreen* screen, uint32 i) {
    return static_cast<Selection*>(
        reinterpret_cast<DeleteProbe*>(screen)->items.dataPtr[i]);
}

int main() {
    // Ctor, GameToSKip = 0, no cloud: slots 0..7, no
    // autosave item; title FES_DEL, saves populated with
    // false, IsSaveLoadDeleteScreen inherited true.
    Reset();
    {
        DeleteScreen* screen = new DeleteScreen();
        DeleteProbe* probe = reinterpret_cast<DeleteProbe*>(screen);
        CHECK(log_ == "charCtor:FES_DEL/1;populate0;");
        CHECK(std::strcmp(probe->titleTag, "FES_DEL") == 0);
        CHECK(screen->hasBack);
        MenuScreen* base = screen;
        CHECK(base->IsSaveLoadDeleteScreen());
        CHECK(probe->items.numEntries == 8);
        for (int32 i = 0; i < 8; i++) {
            Selection* item = ItemAt(screen, i);
            CHECK(!item->autosave && item->slotNum == i);
            CHECK(std::strcmp(item->tag, "") == 0);
        }
        delete screen; // D0 through the implicit destructor
    }
    // Ctor, UseCloudSaves set (any non-zero byte): cloud
    // slots 6/7 are skipped, 0..5 remain.
    Reset();
    stubUseCloudSaves = 2;
    {
        DeleteScreen screen;
        DeleteProbe* probe = reinterpret_cast<DeleteProbe*>(&screen);
        CHECK(probe->items.numEntries == 6);
        for (int32 i = 0; i < 6; i++)
            CHECK(ItemAt(&screen, i)->slotNum == i);
    }
    // Ctor, GameToSKip = 7: slot 0 only. >= 8: no items.
    Reset();
    stubGameToSkip = 7;
    {
        DeleteScreen screen;
        DeleteProbe* probe = reinterpret_cast<DeleteProbe*>(&screen);
        CHECK(probe->items.numEntries == 1);
        CHECK(ItemAt(&screen, 0)->slotNum == 0);
    }
    Reset();
    stubGameToSkip = 8;
    {
        DeleteScreen screen;
        CHECK(reinterpret_cast<DeleteProbe*>(&screen)
                  ->items.numEntries == 0);
    }
    Reset();
    stubGameToSkip = 9;
    {
        DeleteScreen screen;
        CHECK(reinterpret_cast<DeleteProbe*>(&screen)
                  ->items.numEntries == 0);
    }
    // Ctor quirk, negative GameToSKip: slots past 7 appear
    // (slot 8 as a plain non-autosave item).
    Reset();
    stubGameToSkip = -1;
    {
        DeleteScreen screen;
        DeleteProbe* probe = reinterpret_cast<DeleteProbe*>(&screen);
        CHECK(probe->items.numEntries == 9);
        CHECK(ItemAt(&screen, 8)->slotNum == 8);
        CHECK(!ItemAt(&screen, 8)->autosave);
    }

    // HandleInput gate: pointer down, HID does not implement
    // MENU_ACCEPT -> return, IsReleased never queried.
    Reset();
    stubLastDevice = 1;
    Menu().pointerState[1] = static_cast<OSPointerState>(1);
    {
        Selection sel(3);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;");
        CHECK(Raw().pendingScreen == nullptr);
    }
    // Implements but not released -> still gated.
    Reset();
    stubLastDevice = 1;
    Menu().pointerState[1] = static_cast<OSPointerState>(1);
    hidImplements = true;
    {
        Selection sel(3);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;rel64;");
        CHECK(Raw().pendingScreen == nullptr);
    }
    // Released bypasses the pointer gate, but a non-zero
    // ms_Slots entry returns before audio/confirm.
    Reset();
    stubLastDevice = 1;
    Menu().pointerState[1] = static_cast<OSPointerState>(1);
    hidImplements = hidReleased = true;
    stubMsSlots[3] = 5;
    needsAmazon = false;
    {
        Selection sel(3);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;rel64;");
        CHECK(Raw().pendingScreen == nullptr);
    }

    // HandleInput success: audio event, YesNoScreen pushed
    // pending (SetPreviousScreen + ProcessPending), then
    // ConfirmDelete(yesData) deletes and repopulates.
    Reset();
    needsAmazon = false;
    {
        DummyScreen* top = new DummyScreen();
        DummyScreen* oldPending = new DummyScreen();
        MenuScreen** stack = static_cast<MenuScreen**>(
            std::malloc(sizeof(MenuScreen*)));
        stack[0] = top;
        Raw().stackData = stack;
        Raw().stackNumAlloced = 1;
        Raw().stackNumEntries = 1;
        Raw().pendingScreen = oldPending;
        Selection* sel = new Selection(3);
        sel->HandleInput(nullptr, 0.0f);
        CHECK(LogHas("audio1/0.0/1.0;"));
        CHECK(LogHas("charCtor:FES_DEL/1;cache;setPrev;"
                     "processPending;"));
        MenuScreen* pending = Raw().pendingScreen;
        CHECK(pending != nullptr && pending != oldPending);
        CHECK(prevScreenSelf == pending && prevScreenArg == top);
        YesNoProbe* yesNo = reinterpret_cast<YesNoProbe*>(pending);
        CHECK(std::strcmp(yesNo->titleTag, "FES_DEL") == 0);
        CHECK(std::strcmp(yesNo->subtitle, "FESZ_QD") == 0);
        CHECK(yesNo->hasBack);
        CHECK(yesNo->yesFunc == &Selection::ConfirmDelete);
        CHECK(yesNo->yesData == sel);
        CHECK(yesNo->noFunc == nullptr);
        CHECK(yesNo->items.numEntries == 2);
        SelectScreen::ActionSelection* noItem =
            static_cast<SelectScreen::ActionSelection*>(
                yesNo->items.dataPtr[0]);
        SelectScreen::ActionSelection* yesItem =
            static_cast<SelectScreen::ActionSelection*>(
                yesNo->items.dataPtr[1]);
        CHECK(std::strcmp(noItem->tag, "FEM_NO") == 0);
        CHECK(std::strcmp(yesItem->tag, "FEM_YES") == 0);
        CHECK(noItem->data == 0 && yesItem->data == 0);
        log_.clear();
        Selection::ConfirmDelete(yesNo->yesData);
        CHECK(log_ == "deleteSlot3;populate1;");
        delete pending;
        delete oldPending;
        delete top;
        delete sel;
        std::free(stack);
    }
    // NeedsAmazonDownload suppresses the audio event; empty
    // stack / no pending skips SetPreviousScreen and
    // ProcessPending.
    Reset();
    needsAmazon = true;
    {
        Selection sel(0);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(!LogHas("audio"));
        CHECK(!LogHas("setPrev"));
        CHECK(!LogHas("processPending"));
        CHECK(Raw().pendingScreen != nullptr);
        delete Raw().pendingScreen;
    }
    // ConfirmDelete failure: no repopulate, nothing else.
    Reset();
    deleteSlotResult = false;
    {
        Selection sel(5);
        Selection::ConfirmDelete(&sel);
        CHECK(log_ == "deleteSlot5;");
    }

    // Deleting a selection through the base pointer (D0).
    Reset();
    {
        SelectScreen::MenuSelection* sel = new Selection(1);
        delete sel;
    }

    if (failures == 0)
        std::printf("test_delete_screen: all checks passed\n");
    return failures ? 1 : 0;
}
