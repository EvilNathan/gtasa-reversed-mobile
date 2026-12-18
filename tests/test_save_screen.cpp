// Host tests for SaveScreen (source/game/HUD/SaveScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_save_screen.cpp
//       source/game/HUD/SaveScreen.cpp
//       source/game/HUD/ConfirmationScreen.cpp
//       -Wl,--allow-multiple-definition
//       -o /tmp/test_save_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CHID, MobileMenu::RemoveTopScreen/ProcessPending,
// CAudioEngine::ReportFrontendAudioEvent, CRGBA) are weak and
// come first, out-of-line; the not-yet-reversed bases
// (CharSelectScreen, SaveSelectScreen, ConfirmationScreen,
// YesNoScreen, OkScreen, CloudWaitScreen) and the remaining
// externals are
// strong test doubles (several have weak inert stubs in
// collision_stubs.cpp). No libc/std/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/SaveScreen.h"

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
static bool saveSlotResult = false;
static bool cloudAvailable = true;
static double timeAccurate = 123.5;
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

// MobileMenu (reversed): weak RemoveTopScreen (protected in
// the header, reached via asm label); gMobileMenu storage is
// strong data below (weak inert copy in collision_stubs.cpp).
extern "C" WEAK void MobileMenuRemoveTopScreen(void*, bool a,
                                               bool b)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
extern "C" WEAK void MobileMenuRemoveTopScreen(void*, bool a,
                                               bool b) {
    log_ += "removeTop";
    log_ += a ? '1' : '0';
    log_ += b ? '1' : '0';
    log_ += ";";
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
int32 stubSaveGameStateType asm("SaveGameStateType");
alignas(16) uint8 stubPcSaveHelper[16] asm("PcSaveHelper");
int32 stubMsSlots[9] asm("_ZN19CGenericGameStorage8ms_SlotsE");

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
void CharSelectScreen::Render(int) {}
float CharSelectScreen::GetMenuLeft() { return 0.0f; }

// SaveSelectScreen base + SaveSelection.
SaveSelectScreen::~SaveSelectScreen() {}
void SaveSelectScreen::Render(int) {}
bool SaveSelectScreen::IsSaveLoadDeleteScreen() { return true; }
CRGBA SaveSelectScreen::SaveSelection::GetColor() {
    return CRGBA();
}
GxtChar* SaveSelectScreen::SaveSelection::GetTitle() {
    return nullptr;
}

// ConfirmationScreen / YesNoScreen / OkScreen.
void ConfirmationScreen::Render(int) {}
float ConfirmationScreen::GetStartY() { return 0.0f; }
YesNoScreen::~YesNoScreen() {}
void YesNoScreen::Render(int) {}
void YesNoScreen::NoFunc(SelectScreen*, int32) { log_ += "no;"; }
void YesNoScreen::YesFunc(SelectScreen*, int32) { log_ += "yes;"; }
OkScreen::~OkScreen() {}
void OkScreen::OkFunc(SelectScreen*, int32) { log_ += "ok;"; }
CloudWaitScreen::~CloudWaitScreen() {}
void CloudWaitScreen::Render(int) {}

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
EXT(bool, IsSCCloudAvailable, "_Z18IsSCCloudAvailablev", ()) {
    log_ += "cloudAvail;";
    return cloudAvailable;
}
EXT(bool, CPcSaveSaveSlot, "_ZN8C_PcSave8SaveSlotEab",
    (void*, int8 slot, bool a)) {
    log_ += "saveSlot" + std::to_string(static_cast<int32>(slot));
    log_ += a ? "/1;" : "/0;";
    return saveSlotResult;
}
double OS_TimeAccurate() {
    log_ += "time;";
    return timeAccurate;
}

// ---- probes / helpers ------------------------------------------------------
struct SaveProbe : SaveScreen {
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
struct OkProbe : OkScreen {
    using ConfirmationScreen::subtitle;
    using OkScreen::okData;
    using OkScreen::okFunc;
    using SelectScreen::items;
    using SelectScreen::titleTag;
};
struct CloudProbe : CloudWaitScreen {
    using CloudWaitScreen::doneData;
    using CloudWaitScreen::doneFunc;
    using CloudWaitScreen::startTime;
    using ConfirmationScreen::subtitle;
    using SelectScreen::items;
    using SelectScreen::titleTag;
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
    saveSlotResult = false;
    cloudAvailable = true;
    prevScreenArg = prevScreenSelf = nullptr;
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    stubLastDevice = 0;
    stubGameToSkip = 0;
    stubUseCloudSaves = 0;
    stubSaveGameStateType = 0;
    std::memset(stubMsSlots, 0, sizeof(stubMsSlots));
}
static bool LogHas(const char* s) {
    return log_.find(s) != std::string::npos;
}
using Selection = SaveScreen::SaveScreenSelection;
static Selection* ItemAt(MenuScreen* screen, uint32 i) {
    return static_cast<Selection*>(
        reinterpret_cast<SaveProbe*>(screen)->items.dataPtr[i]);
}

int main() {
    // Ctor, GameToSKip = 0: slots 0..7, no autosave item,
    // deferredSelection nullptr, ownerScreen back-reference.
    Reset();
    {
        SaveScreen* screen = new SaveScreen();
        SaveProbe* probe = reinterpret_cast<SaveProbe*>(screen);
        CHECK(log_ == "charCtor:FET_SG/1;populate0;");
        CHECK(std::strcmp(probe->titleTag, "FET_SG") == 0);
        CHECK(screen->hasBack);
        CHECK(screen->deferredSelection == nullptr);
        CHECK(probe->items.numEntries == 8);
        for (int32 i = 0; i < 8; i++) {
            Selection* item = ItemAt(screen, i);
            CHECK(!item->autosave && item->slotNum == i);
            CHECK(&item->ownerScreen == screen);
            CHECK(std::strcmp(item->tag, "") == 0);
        }
        delete screen; // D0 through the implicit destructor
    }
    // Ctor, GameToSKip > 7: no items at all.
    Reset();
    stubGameToSkip = 8;
    {
        SaveScreen screen;
        CHECK(reinterpret_cast<SaveProbe*>(&screen)
                  ->items.numEntries == 0);
    }
    Reset();
    stubGameToSkip = 7;
    {
        SaveScreen screen;
        SaveProbe* probe = reinterpret_cast<SaveProbe*>(&screen);
        CHECK(probe->items.numEntries == 1);
        CHECK(ItemAt(&screen, 0)->slotNum == 0);
    }
    // Ctor quirk, negative GameToSKip: slots past 7 appear.
    Reset();
    stubGameToSkip = -1;
    {
        SaveScreen screen;
        SaveProbe* probe = reinterpret_cast<SaveProbe*>(&screen);
        CHECK(probe->items.numEntries == 9);
        CHECK(ItemAt(&screen, 8)->slotNum == 8);
    }

    // HandleInput gate: pointer down, HID does not implement
    // MENU_ACCEPT -> return, IsReleased never queried.
    Reset();
    stubLastDevice = 1;
    Menu().pointerState[1] = static_cast<OSPointerState>(1);
    {
        SaveScreen screen;
        log_.clear();
        Selection sel(screen, false, 3);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;");
    }
    // Implements but not released -> still gated.
    Reset();
    stubLastDevice = 1;
    Menu().pointerState[1] = static_cast<OSPointerState>(1);
    hidImplements = true;
    {
        SaveScreen screen;
        log_.clear();
        Selection sel(screen, false, 3);
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;rel64;");
    }

    // Empty slot: audio event, YesNoScreen pushed pending
    // (SetPreviousScreen + ProcessPending), then
    // ConfirmSave(yesData) saves; zero result -> success
    // OkScreen FES_SSC/SaveDone/nullptr, SaveGameStateType 6.
    Reset();
    needsAmazon = false;
    {
        SaveScreen screen;
        DummyScreen* top = new DummyScreen();
        DummyScreen* oldPending = new DummyScreen();
        MenuScreen** stack = static_cast<MenuScreen**>(
            std::malloc(sizeof(MenuScreen*)));
        stack[0] = top;
        Raw().stackData = stack;
        Raw().stackNumAlloced = 1;
        Raw().stackNumEntries = 1;
        Raw().pendingScreen = oldPending;
        Selection* sel = new Selection(screen, false, 3);
        log_.clear();
        sel->HandleInput(nullptr, 0.0f);
        CHECK(LogHas("audio1/0.0/1.0;"));
        CHECK(LogHas("charCtor:FET_SG/1;cache;setPrev;"
                     "processPending;"));
        MenuScreen* pending = Raw().pendingScreen;
        CHECK(pending != nullptr && pending != oldPending);
        CHECK(prevScreenSelf == pending && prevScreenArg == top);
        YesNoProbe* yesNo = reinterpret_cast<YesNoProbe*>(pending);
        CHECK(std::strcmp(yesNo->titleTag, "FET_SG") == 0);
        CHECK(std::strcmp(yesNo->subtitle, "FESZ_QO") == 0);
        CHECK(yesNo->yesFunc == &Selection::ConfirmSave);
        CHECK(yesNo->yesData == sel);
        CHECK(yesNo->noFunc == nullptr);
        CHECK(yesNo->items.numEntries == 2);
        CHECK(std::strcmp(yesNo->items.dataPtr[0]->tag,
                          "FEM_NO") == 0);
        CHECK(std::strcmp(yesNo->items.dataPtr[1]->tag,
                          "FEM_YES") == 0);
        log_.clear();
        Raw().pendingScreen = nullptr;
        Selection::ConfirmSave(yesNo->yesData);
        CHECK(log_ == "saveSlot3/0;charCtor:FET_SG/1;setPrev;");
        CHECK(stubSaveGameStateType == 6);
        MenuScreen* okPending = Raw().pendingScreen;
        CHECK(okPending != nullptr);
        OkProbe* ok = reinterpret_cast<OkProbe*>(okPending);
        CHECK(std::strcmp(ok->subtitle, "FES_SSC") == 0);
        CHECK(ok->okFunc == &Selection::SaveDone);
        CHECK(ok->okData == nullptr);
        CHECK(ok->items.numEntries == 1);
        CHECK(std::strcmp(ok->items.dataPtr[0]->tag, "FEM_OK") ==
              0);
        delete okPending;
        delete pending;
        delete oldPending;
        delete sel;
        delete top;
        std::free(stack);
    }

    // Occupied slot: saves immediately, no confirmation;
    // non-zero SaveSlot result -> failure OkScreen
    // FES_SVF/SaveFailed/nullptr; SaveFailed is a no-op.
    Reset();
    stubMsSlots[2] = 5;
    saveSlotResult = true;
    {
        SaveScreen screen;
        Selection sel(screen, false, 2);
        log_.clear();
        sel.HandleInput(nullptr, 0.0f);
        CHECK(LogHas("saveSlot2/0;"));
        CHECK(!LogHas("cache;"));
        MenuScreen* pending = Raw().pendingScreen;
        CHECK(pending != nullptr);
        OkProbe* ok = reinterpret_cast<OkProbe*>(pending);
        CHECK(std::strcmp(ok->subtitle, "FES_SVF") == 0);
        CHECK(ok->okFunc == &Selection::SaveFailed);
        CHECK(ok->okData == nullptr);
        log_.clear();
        Selection::SaveFailed(nullptr);
        CHECK(log_.empty());
        delete pending;
    }

    // Cloud slot 6/7 with UseCloudSaves: unavailable cloud
    // drops the input before audio; available cloud saves
    // and pushes CloudWaitScreen, ignoring the SaveSlot
    // result (here: failure result still waits).
    Reset();
    stubUseCloudSaves = 1;
    cloudAvailable = false;
    needsAmazon = false;
    {
        SaveScreen screen;
        Selection sel(screen, false, 6);
        log_.clear();
        sel.HandleInput(nullptr, 0.0f);
        CHECK(log_ == "impl64;cloudAvail;");
        CHECK(Raw().pendingScreen == nullptr);
    }
    Reset();
    stubUseCloudSaves = 1;
    cloudAvailable = true;
    stubMsSlots[7] = 1;
    saveSlotResult = true;
    {
        SaveScreen screen;
        Selection sel(screen, false, 7);
        log_.clear();
        sel.HandleInput(nullptr, 0.0f);
        CHECK(LogHas("cloudAvail;"));
        CHECK(LogHas("saveSlot7/0;"));
        CHECK(LogHas("charCtor:FET_SG/0;"));
        CHECK(LogHas("time;"));
        MenuScreen* pending = Raw().pendingScreen;
        CHECK(pending != nullptr);
        CloudProbe* cloud =
            reinterpret_cast<CloudProbe*>(pending);
        CHECK(std::strcmp(cloud->titleTag, "FET_SG") == 0);
        CHECK(std::strcmp(cloud->subtitle, "FESZ_WR") == 0);
        CHECK(cloud->doneFunc == &Selection::SaveDone);
        CHECK(cloud->doneData == &sel);
        CHECK(cloud->startTime == timeAccurate);
        CHECK(cloud->items.numEntries == 0);
        CHECK(!pending->hasBack);
        delete pending;
    }
    // Cloud slot without UseCloudSaves: no availability query.
    Reset();
    stubMsSlots[6] = 1;
    {
        SaveScreen screen;
        Selection sel(screen, false, 6);
        log_.clear();
        sel.HandleInput(nullptr, 0.0f);
        CHECK(!LogHas("cloudAvail;"));
        CHECK(LogHas("saveSlot6/0;"));
        delete Raw().pendingScreen;
    }

    // SaveDone ignores its data: with >= 2 stack entries the
    // second-from-top is re-pointed at the top, then
    // RemoveTopScreen(false, false); with < 2 entries only
    // the removal runs.
    Reset();
    {
        DummyScreen below;
        DummyScreen top;
        MenuScreen* stack[2] = {&below, &top};
        Raw().stackData = stack;
        Raw().stackNumAlloced = 2;
        Raw().stackNumEntries = 2;
        Selection::SaveDone(nullptr);
        CHECK(prevScreenSelf == &below && prevScreenArg == &top);
        CHECK(log_ == "setPrev;removeTop00;");
        log_.clear();
        prevScreenSelf = prevScreenArg = nullptr;
        Raw().stackNumEntries = 1;
        Selection::SaveDone(nullptr);
        CHECK(prevScreenSelf == nullptr);
        CHECK(log_ == "removeTop00;");
        log_.clear();
        Raw().stackNumEntries = 0;
        Selection::SaveDone(nullptr);
        CHECK(log_ == "removeTop00;");
    }

    // Deleting a selection through the base pointer (D0).
    Reset();
    {
        SaveScreen screen;
        SelectScreen::MenuSelection* sel =
            new Selection(screen, false, 1);
        delete sel;
    }

    if (failures == 0)
        std::printf("test_save_screen: all checks passed\n");
    return failures ? 1 : 0;
}
