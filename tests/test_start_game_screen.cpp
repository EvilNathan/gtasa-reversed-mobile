// Host tests for StartGameScreen
// (source/game/HUD/StartGameScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_start_game_screen.cpp
//       source/game/HUD/StartGameScreen.cpp
//       -o /tmp/test_start_game_screen
// Stubs for already-reversed symbols (MenuScreen, FlowScreen,
// TextureDatabaseRuntime) are weak and come first; the rest
// are strong test doubles (several have weak inert stubs in
// collision_stubs.cpp). The three external vtable symbols the
// TU references are provided as plain data arrays, like
// test_main_menu_screen.cpp does for _ZTV15StartGameScreen;
// no vptr is asserted. No libc/std/new/delete/typeinfo
// stubs.
#undef NDEBUG
#include "../source/game/HUD/StartGameScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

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
static std::string order;
static bool stubPlaying = false;
static int cntPlaying, cntFlowDtor;
static std::vector<std::pair<int32, int32>> menuStats;
static std::vector<bool> populateArgs;
static bool loadCtorArg;
static const char* charCtorTitle;
static bool charCtorBack;
static void* prevScreenArg;
static int cntSetPrev, cntProcessPending;
struct AddedItem {
    const char* tag;
    int32 slotNum;
    bool autosave;
};
static std::vector<AddedItem> addedItems;
static std::vector<int> deletedOrder;
static bool flowCtorArgs[2];

static RwTexture stubTex;
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
     (const char*)) {
    return &stubTex;
}

// MenuScreen base (reversed): weak definitions.
WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen*) {}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

// FlowScreen base (reversed): weak definitions.
WEAK FlowScreen::FlowScreen(bool withBack, bool isPauseScreen_)
    : MenuScreen(withBack), isPauseScreen(isPauseScreen_),
      presentsTex(nullptr), hasBriefs(false), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0),
      statsStart(0.0f), briefsEnd(0.0f), selectedItem(0),
      curItemOffset(0.0f), selectOnScroll(false),
      items{0, 0, nullptr}, lastMouseCoords(0.0f, 0.0f),
      totalOffset(0.0f), timeClicked(0) {
    flowCtorArgs[0] = withBack;
    flowCtorArgs[1] = isPauseScreen_;
}
WEAK FlowScreen::~FlowScreen() { cntFlowDtor++; }
WEAK void FlowScreen::Update(float) {}
WEAK void FlowScreen::Render(int) {}
WEAK void FlowScreen::GainedFocus() {}
WEAK void FlowScreen::SetPreviousScreen(MenuScreen*) {}
WEAK bool FlowScreen::IsFlowScreen() { return true; }
WEAK bool FlowScreen::IsPauseScreen() { return isPauseScreen; }
WEAK bool FlowScreen::IsFlow() { return true; }
WEAK void FlowScreen::OnBack() {}
WEAK void FlowScreen::OnStats() {}
WEAK void FlowScreen::OnBriefs() {}

// ---- globals (strong data; weak inert copies exist in
// collision_stubs.cpp) ------------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");
int32 stubSkipFrame asm("skipFrame");
int32 stubGameToSkip asm("GameToSKip");
uint8 stubUseCloudSaves asm("UseCloudSaves");

// External vtable data (see file header). Slot 5
// (SetPreviousScreen) of the DeleteScreen table records its
// argument; the object vptr the TU installs points at
// table+0x10, so slot 5 is array index 7.
static void RecordSetPrev(void*, void* prev) {
    cntSetPrev++;
    prevScreenArg = prev;
}
alignas(16) void* stubSaveSelectVtbl[16]
    asm("_ZTV16SaveSelectScreen");
alignas(16) void* stubDeleteVtbl[16] asm("_ZTV12DeleteScreen");
alignas(16) void* stubDeleteSelectionVtbl[16]
    asm("_ZTVN12DeleteScreen21DeleteScreenSelectionE");

// ---- strong doubles for external symbols ------------------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(void, AddMenuStat, "_Z11AddMenuStat8MenuStati",
    (int32 stat, int32 value)) {
    order += 'S';
    menuStats.emplace_back(stat, value);
}
EXT(void, UpdateCloudSaves, "_Z16UpdateCloudSavesv", ()) {
    order += 'C';
}
EXT(void, MenuPopulateSaves, "_Z18Menu_PopulateSavesb",
    (bool a)) {
    order += 'P';
    populateArgs.push_back(a);
}
EXT(bool, MenuIsPlayingGame, "_Z18Menu_IsPlayingGameb", (bool)) {
    cntPlaying++;
    return stubPlaying;
}
EXT(void, MenuNewGame, "_Z12Menu_NewGamev", ()) { order += 'N'; }
EXT(void, MenuDrawLoadScreen, "_Z19Menu_DrawLoadScreenbi",
    (bool a, int32 b)) {
    order += 'D';
    CHECK(a && b == 0);
}
EXT(void, MenuSwitchOffToGame, "_Z20Menu_SwitchOffToGamev", ()) {
    order += 'O';
}
EXT(void, MobileMenuUnload, "_ZN10MobileMenu6UnloadEv", (void*)) {
    order += 'U';
}
EXT(void, MobileMenuProcessPending,
    "_ZN10MobileMenu14ProcessPendingEv", (void*)) {
    order += 'p';
    cntProcessPending++;
}
static void* fakeLoadVtbl[8];
EXT(void, LoadScreenCtor, "_ZN10LoadScreenC2Eb",
    (void* self, bool shouldConfirm)) {
    order += 'L';
    loadCtorArg = shouldConfirm;
    *reinterpret_cast<void**>(self) = fakeLoadVtbl;
}
EXT(void, CharSelectScreenCtor, "_ZN16CharSelectScreenC2EPKcb",
    (void*, const char* title, bool withBack)) {
    order += 'c';
    charCtorTitle = title;
    charCtorBack = withBack;
}
EXT(void, SelectScreenAddItem,
    "_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE",
    (void*, void* item)) {
    uint8* raw = static_cast<uint8*>(item);
    addedItems.push_back(
        {*reinterpret_cast<const char**>(raw + 8),
         *reinterpret_cast<int32*>(raw + 0x10), raw[0x14] != 0});
    std::free(item);
}

// ---- helpers ---------------------------------------------------------------
static uint32 ItemCount(const void* screen) {
    return *reinterpret_cast<const uint32*>(
        static_cast<const uint8*>(screen) + 0x5C);
}
static const char* ItemText(const void* screen, uint32 i) {
    uint8* data = *reinterpret_cast<uint8* const*>(
        static_cast<const uint8*>(screen) + 0x60);
    return *reinterpret_cast<const char**>(data + i * 0x18 + 8);
}
static void* ItemCallback(const void* screen, uint32 i) {
    uint8* data = *reinterpret_cast<uint8* const*>(
        static_cast<const uint8*>(screen) + 0x60);
    return *reinterpret_cast<void**>(data + i * 0x18 + 0x10);
}
static void FreeItems(void* screen) {
    std::free(*reinterpret_cast<void**>(
        static_cast<uint8*>(screen) + 0x60));
}
static void*& Pending() {
    return *reinterpret_cast<void**>(stubMobileMenu + 0x30);
}
static void SetStack(MenuScreen** stack, uint32 count) {
    *reinterpret_cast<uint32*>(stubMobileMenu + 0x24) = count;
    *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28) = stack;
}
static void Reset() {
    order.clear();
    stubPlaying = false;
    cntPlaying = cntSetPrev = cntProcessPending = 0;
    menuStats.clear();
    populateArgs.clear();
    addedItems.clear();
    deletedOrder.clear();
    prevScreenArg = nullptr;
    stubSkipFrame = 0;
    stubGameToSkip = 0;
    stubUseCloudSaves = 0;
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
}

// Fake stacked screens for the delete-all loop.
struct FakeScreen {
    void** vtbl;
    int id;
};
static void FakeDelete(FakeScreen* s) {
    deletedOrder.push_back(s->id);
}
static void* fakeVtbl[2] = {nullptr,
                            reinterpret_cast<void*>(&FakeDelete)};

int main() {
    std::memset(&stubTex, 0, sizeof(stubTex));
    fakeLoadVtbl[5] = reinterpret_cast<void*>(&RecordSetPrev);
    stubDeleteVtbl[7] = reinterpret_cast<void*>(&RecordSetPrev);

    // Ctor: FlowScreen(true, false), three items in order.
    Reset();
    {
        StartGameScreen screen;
        CHECK(flowCtorArgs[0] && !flowCtorArgs[1]);
        CHECK(ItemCount(&screen) == 3);
        CHECK(std::strcmp(ItemText(&screen, 0), "FES_NGA") == 0);
        CHECK(std::strcmp(ItemText(&screen, 1), "FET_LG") == 0);
        CHECK(std::strcmp(ItemText(&screen, 2), "FES_DEL") == 0);
        CHECK(ItemCallback(&screen, 0) ==
              reinterpret_cast<void*>(
                  &StartGameScreen::OnNewGameCheck));
        CHECK(ItemCallback(&screen, 1) ==
              reinterpret_cast<void*>(
                  &StartGameScreen::OnLoadGame));
        CHECK(ItemCallback(&screen, 2) ==
              reinterpret_cast<void*>(
                  &StartGameScreen::OnDeleteGame));
        FreeItems(&screen);
    }
    // Deleting destructor runs the FlowScreen destructor.
    Reset();
    cntFlowDtor = 0;
    {
        StartGameScreen* screen = new StartGameScreen();
        FreeItems(screen);
        delete screen;
    }
    CHECK(cntFlowDtor == 1);

    // OnNewGameCheck while playing: new game, load screen,
    // unload, delete stack top-down (null skipped), switch
    // off, skipFrame, resumable cleared. Playing is queried
    // twice.
    Reset();
    stubPlaying = true;
    {
        FakeScreen a{fakeVtbl, 1}, b{fakeVtbl, 2};
        MenuScreen* stack[3] = {
            reinterpret_cast<MenuScreen*>(&a), nullptr,
            reinterpret_cast<MenuScreen*>(&b)};
        SetStack(stack, 3);
        Pending() = &a;
        stubMobileMenu[0x74] = 1;
        stubMobileMenu[0x8D] = 1;
        StartGameScreen::OnNewGameCheck();
        CHECK(order == "NDUO");
        CHECK(cntPlaying == 2);
        CHECK(deletedOrder.size() == 2);
        CHECK(deletedOrder[0] == 2 && deletedOrder[1] == 1);
        CHECK(*reinterpret_cast<uint32*>(stubMobileMenu + 0x24) ==
              0);
        CHECK(Pending() == nullptr);
        CHECK(stubMobileMenu[0x8D] == 0);
        CHECK(stubMobileMenu[0x74] == 0);
        CHECK(stubSkipFrame == 2);
    }
    // OnNewGameCheck not playing: no load screen/skipFrame,
    // empty stack is fine.
    Reset();
    stubMobileMenu[0x74] = 1;
    StartGameScreen::OnNewGameCheck();
    CHECK(order == "NUO");
    CHECK(cntPlaying == 2);
    CHECK(stubSkipFrame == 0);
    CHECK(stubMobileMenu[0x74] == 0);

    // OnLoadGame: cloud update, populate, stat 6, LoadScreen
    // (playing) parked as pending; previous screen linked,
    // old pending flushed first.
    Reset();
    stubPlaying = true;
    {
        FakeScreen top{fakeVtbl, 7}, old{fakeVtbl, 8};
        MenuScreen* stack[1] = {
            reinterpret_cast<MenuScreen*>(&top)};
        SetStack(stack, 1);
        Pending() = &old;
        StartGameScreen::OnLoadGame();
        CHECK(order == "CPSLp");
        CHECK(populateArgs.size() == 1 && !populateArgs[0]);
        CHECK(menuStats.size() == 1 && menuStats[0].first == 6 &&
              menuStats[0].second == 1);
        CHECK(loadCtorArg);
        CHECK(cntSetPrev == 1 && prevScreenArg == &top);
        CHECK(cntProcessPending == 1);
        CHECK(Pending() != nullptr && Pending() != &old);
        std::free(Pending());
    }
    // OnLoadGame not playing, empty stack, no pending: no
    // SetPreviousScreen / ProcessPending.
    Reset();
    StartGameScreen::OnLoadGame();
    CHECK(order == "CPSL");
    CHECK(!loadCtorArg);
    CHECK(cntSetPrev == 0 && cntProcessPending == 0);
    CHECK(Pending() != nullptr);
    std::free(Pending());

    // OnDeleteGame, GameToSKip=0, no cloud: slots 0..7, all
    // non-autosave with empty tag; stat 8; pending parked.
    Reset();
    {
        FakeScreen top{fakeVtbl, 7};
        MenuScreen* stack[1] = {
            reinterpret_cast<MenuScreen*>(&top)};
        SetStack(stack, 1);
        StartGameScreen::OnDeleteGame();
        CHECK(order == "ScP");
        CHECK(menuStats.size() == 1 && menuStats[0].first == 8 &&
              menuStats[0].second == 1);
        CHECK(std::strcmp(charCtorTitle, "FES_DEL") == 0);
        CHECK(charCtorBack);
        CHECK(populateArgs.size() == 1 && !populateArgs[0]);
        CHECK(addedItems.size() == 8);
        for (int32 i = 0; i < 8; i++) {
            CHECK(addedItems[i].slotNum == i);
            CHECK(!addedItems[i].autosave);
            CHECK(std::strcmp(addedItems[i].tag, "") == 0);
        }
        CHECK(cntSetPrev == 1 && prevScreenArg == &top);
        CHECK(Pending() != nullptr);
        std::free(Pending());
    }
    // Cloud saves on: slots 6 and 7 are skipped.
    Reset();
    stubUseCloudSaves = 1;
    StartGameScreen::OnDeleteGame();
    CHECK(addedItems.size() == 6);
    for (int32 i = 0; i < 6; i++)
        CHECK(addedItems[i].slotNum == i);
    std::free(Pending());
    // Any non-zero UseCloudSaves byte counts (bool8).
    Reset();
    stubUseCloudSaves = 0x80;
    StartGameScreen::OnDeleteGame();
    CHECK(addedItems.size() == 6);
    std::free(Pending());
    // GameToSKip=1: slots 0..6. GameToSKip=8: none.
    Reset();
    stubGameToSkip = 1;
    StartGameScreen::OnDeleteGame();
    CHECK(addedItems.size() == 7);
    CHECK(addedItems[6].slotNum == 6);
    std::free(Pending());
    Reset();
    stubGameToSkip = 8;
    StartGameScreen::OnDeleteGame();
    CHECK(addedItems.empty());
    CHECK(Pending() != nullptr);
    std::free(Pending());
    // Negative GameToSKip widens the scan past slot 7
    // (quirk kept).
    Reset();
    stubGameToSkip = -1;
    StartGameScreen::OnDeleteGame();
    CHECK(addedItems.size() == 9);
    CHECK(addedItems[8].slotNum == 8);
    std::free(Pending());

    if (failures == 0)
        std::printf("test_start_game_screen: all checks passed\n");
    return failures ? 1 : 0;
}
