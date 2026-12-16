// Host tests for MainMenuScreen
// (source/game/HUD/MainMenuScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_main_menu_screen.cpp
//       source/game/HUD/MainMenuScreen.cpp
//       -o /tmp/test_main_menu_screen
// Stubs for already-reversed symbols (MenuScreen, FlowScreen,
// MobileMenu, TextureDatabaseRuntime) are weak and come first;
// the rest are strong test doubles (several have weak inert
// stubs in collision_stubs.cpp). No libc/std/new/delete/
// vtable/typeinfo stubs, and no vptr assertions.
#include "../source/game/HUD/MainMenuScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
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
static bool stubPlaying = false;
static bool stubSlotValid = false;
static int32 stubKeyboard = 0;
static int64 stubDate[16] = {};
static std::vector<std::pair<int32, int32>> menuStats;
static int cntUnload, cntSwitchOff, cntNewGame, cntPopulate;
static int cntLoadSlot, lastLoadSlot, cntFlowUpdate;
static int cntGenerate, cntSettingsCtor, cntStartCb[3];
static MenuScreen* pushedScreen = nullptr;
static bool pushedImmediate = false;
static int cntPush;
static bool flowCtorArgs[2];
static std::vector<int> deletedOrder;

static RwTexture stubTex;
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
     (const char*)) {
    return &stubTex;
}
WEXT(void, MobileMenuUnload, "_ZN10MobileMenu6UnloadEv", (void*)) {
    cntUnload++;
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
WEAK void MenuScreen::PushScreen(MenuScreen* screen,
                                 bool immediate) {
    pushedScreen = screen;
    pushedImmediate = immediate;
    cntPush++;
}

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
WEAK FlowScreen::~FlowScreen() {}
WEAK void FlowScreen::Update(float) { cntFlowUpdate++; }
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
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");
int32 stubSkipFrame asm("skipFrame");
int32 stubLastSave asm("lastSaveForResume");
int32 stubGameToSkip asm("GameToSKip");
int32 stubMsSlots[16] asm("_ZN19CGenericGameStorage8ms_SlotsE");
alignas(16) uint8 stubPreviousBriefs[0x30]
    asm("_ZN9CMessages14PreviousBriefsE");
alignas(16) uint8 stubPcSaveHelper[0x10] asm("PcSaveHelper");
alignas(16) void* stubStartGameVtbl[16] asm("_ZTV15StartGameScreen");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(void, AddMenuStat, "_Z11AddMenuStat8MenuStati",
    (int32 stat, int32 value)) {
    menuStats.emplace_back(stat, value);
}
EXT(bool, MenuIsPlayingGame, "_Z18Menu_IsPlayingGameb", (bool)) {
    return stubPlaying;
}
EXT(void, MenuPopulateSaves, "_Z18Menu_PopulateSavesb", (bool)) {
    cntPopulate++;
}
EXT(void, MenuNewGame, "_Z12Menu_NewGamev", ()) { cntNewGame++; }
EXT(void, MenuLoadSlot, "_Z13Menu_LoadSloti", (int32 slot)) {
    cntLoadSlot++;
    lastLoadSlot = slot;
}
EXT(void, MenuSwitchOffToGame, "_Z20Menu_SwitchOffToGamev", ()) {
    cntSwitchOff++;
}
EXT(int32, LIBKeyboardState, "_Z17LIB_KeyboardState13OSKeyboardKey",
    (int32)) {
    return stubKeyboard;
}
EXT(bool, CheckSlotDataValid,
    "_ZN19CGenericGameStorage18CheckSlotDataValidEib",
    (int32, bool)) {
    return stubSlotValid;
}
EXT(void, GenerateGameFilename,
    "_ZN8C_PcSave20GenerateGameFilenameEiPc",
    (void*, int32 slot, char* name)) {
    cntGenerate++;
    std::sprintf(name, "slot%d", slot);
}
EXT(int64, OSFileGetDate, "_Z14OS_FileGetDate14OSFileDataAreaPKc",
    (int32, const char* name)) {
    return stubDate[name[4] - '0'];
}
EXT(void, SettingsScreenCtor, "_ZN14SettingsScreenC2Ev", (void*)) {
    cntSettingsCtor++;
}
EXT(void, StartGameOnNewGameCheck,
    "_ZN15StartGameScreen14OnNewGameCheckEv", ()) {
    cntStartCb[0]++;
}
EXT(void, StartGameOnLoadGame, "_ZN15StartGameScreen10OnLoadGameEv",
    ()) {
    cntStartCb[1]++;
}
EXT(void, StartGameOnDeleteGame,
    "_ZN15StartGameScreen12OnDeleteGameEv", ()) {
    cntStartCb[2]++;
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
static int32& QuitField() {
    return *reinterpret_cast<int32*>(stubRsGlobal + 0x14);
}
static void Reset() {
    stubPlaying = false;
    stubSlotValid = false;
    stubKeyboard = 0;
    menuStats.clear();
    cntUnload = cntSwitchOff = cntNewGame = cntPopulate = 0;
    cntLoadSlot = cntFlowUpdate = cntGenerate = 0;
    cntSettingsCtor = cntPush = 0;
    pushedScreen = nullptr;
    stubSkipFrame = 0;
    QuitField() = 0;
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    std::memset(stubPreviousBriefs, 0, sizeof(stubPreviousBriefs));
    for (int i = 0; i < 16; i++)
        stubMsSlots[i] = 1;
    stubGameToSkip = 0;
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

    // Pause ctor: FlowScreen(true,true), 5 items with briefs.
    Reset();
    *reinterpret_cast<void**>(stubPreviousBriefs + 8) = &stubTex;
    {
        MainMenuScreen screen(true);
        CHECK(flowCtorArgs[0] && flowCtorArgs[1]);
        CHECK(ItemCount(&screen) == 5);
        CHECK(std::strcmp(ItemText(&screen, 0), "FEP_RES") == 0);
        CHECK(std::strcmp(ItemText(&screen, 1), "FEP_OPT") == 0);
        CHECK(std::strcmp(ItemText(&screen, 2), "FEH_STA") == 0);
        CHECK(std::strcmp(ItemText(&screen, 3), "FEH_BRI") == 0);
        CHECK(std::strcmp(ItemText(&screen, 4), "FEP_STG") == 0);
        CHECK(ItemCallback(&screen, 0) ==
              reinterpret_cast<void*>(&MainMenuScreen::OnResume));
        CHECK(ItemCallback(&screen, 4) ==
              reinterpret_cast<void*>(&MainMenuScreen::OnStartGame));
        FreeItems(&screen);
    }
    // Pause without briefs: 4 items.
    Reset();
    {
        MainMenuScreen screen(true);
        CHECK(ItemCount(&screen) == 4);
        CHECK(std::strcmp(ItemText(&screen, 3), "FEP_STG") == 0);
        FreeItems(&screen);
    }
    // Title ctor with CP save: Resume/Start/Settings/Quit.
    Reset();
    stubLastSave = 8;
    stubSlotValid = true;
    {
        MainMenuScreen screen(false);
        CHECK(!flowCtorArgs[0] && !flowCtorArgs[1]);
        CHECK(ItemCount(&screen) == 4);
        CHECK(std::strcmp(ItemText(&screen, 0), "FEP_RES") == 0);
        CHECK(std::strcmp(ItemText(&screen, 3), "FEP_QUI") == 0);
        CHECK(ItemCallback(&screen, 3) ==
              reinterpret_cast<void*>(&MainMenuScreen::OnExit));
        FreeItems(&screen);
    }
    // Title without CP save: no Resume.
    Reset();
    stubLastSave = 8;
    stubSlotValid = false;
    {
        MainMenuScreen screen(false);
        CHECK(ItemCount(&screen) == 3);
        CHECK(std::strcmp(ItemText(&screen, 0), "FEP_STG") == 0);
        FreeItems(&screen);
    }

    // HasCPSave date picking + caching.
    Reset();
    stubSlotValid = true;
    {
        MainMenuScreen screen(false);
        FreeItems(&screen);
        stubDate[9] = 200;
        stubDate[8] = 100;
        stubLastSave = -1;
        CHECK(screen.HasCPSave());
        CHECK(stubLastSave == 9);
        int gen = cntGenerate;
        CHECK(screen.HasCPSave());
        CHECK(cntGenerate == gen); // cached
        stubDate[9] = 50;
        stubLastSave = -1;
        CHECK(screen.HasCPSave());
        CHECK(stubLastSave == 8);
        stubDate[9] = stubDate[8] = 0;
        stubLastSave = -1;
        CHECK(screen.HasCPSave());
        CHECK(stubLastSave == 8); // zero dates fall back to 8
    }

    // Update: title + keyboard 3 quits without FlowScreen::Update.
    Reset();
    stubLastSave = 8;
    {
        MainMenuScreen screen(false);
        stubKeyboard = 3;
        screen.Update(0.1f);
        CHECK(QuitField() == 1);
        CHECK(cntFlowUpdate == 0);
        QuitField() = 0;
        stubKeyboard = 0;
        screen.Update(0.1f);
        CHECK(QuitField() == 0);
        CHECK(cntFlowUpdate == 1);
        FreeItems(&screen);
    }
    // Pause Update always forwards; OnBack title quits.
    Reset();
    {
        MainMenuScreen screen(true);
        stubKeyboard = 3;
        screen.Update(0.1f);
        CHECK(QuitField() == 0);
        CHECK(cntFlowUpdate == 1);
        FreeItems(&screen);
    }
    Reset();
    stubLastSave = 8;
    {
        MainMenuScreen screen(false);
        screen.OnBack();
        CHECK(QuitField() == 1);
        CHECK(cntUnload == 0);
        FreeItems(&screen);
    }
    MainMenuScreen::OnExit();
    CHECK(QuitField() == 1);

    // OnBack pause: unload, delete stack top-down (null
    // skipped), clear pending/isMapMode, skipFrame when playing.
    Reset();
    stubPlaying = true;
    {
        MainMenuScreen screen(true);
        FakeScreen a{fakeVtbl, 1}, b{fakeVtbl, 2};
        MenuScreen* stack[3] = {
            reinterpret_cast<MenuScreen*>(&a), nullptr,
            reinterpret_cast<MenuScreen*>(&b)};
        *reinterpret_cast<uint32*>(stubMobileMenu + 0x24) = 3;
        *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28) =
            stack;
        *reinterpret_cast<void**>(stubMobileMenu + 0x30) = &a;
        stubMobileMenu[0x8D] = 1;
        deletedOrder.clear();
        screen.OnBack();
        CHECK(cntUnload == 1);
        CHECK(cntSwitchOff == 1);
        CHECK(deletedOrder.size() == 2);
        CHECK(deletedOrder[0] == 2 && deletedOrder[1] == 1);
        CHECK(*reinterpret_cast<uint32*>(stubMobileMenu + 0x24) ==
              0);
        CHECK(*reinterpret_cast<void**>(stubMobileMenu + 0x30) ==
              nullptr);
        CHECK(stubMobileMenu[0x8D] == 0);
        CHECK(stubSkipFrame == 2);
        FreeItems(&screen);
    }

    // OnResume: loads valid slot when not playing.
    Reset();
    stubLastSave = 9;
    stubSlotValid = true;
    stubMobileMenu[0x74] = 1;
    MainMenuScreen::OnResume();
    CHECK(menuStats.size() == 1 && menuStats[0].first == 1 &&
          menuStats[0].second == 1);
    CHECK(cntLoadSlot == 1 && lastLoadSlot == 9);
    CHECK(cntUnload == 1 && cntSwitchOff == 1);
    CHECK(stubMobileMenu[0x74] == 0);
    CHECK(stubSkipFrame == 0); // not playing
    // OnResume while playing: no load.
    Reset();
    stubPlaying = true;
    stubLastSave = 9;
    stubSlotValid = true;
    MainMenuScreen::OnResume();
    CHECK(cntLoadSlot == 0);
    CHECK(stubSkipFrame == 2);

    // OnSettings: stat + push SettingsScreen immediately.
    Reset();
    MainMenuScreen::OnSettings();
    CHECK(menuStats.size() == 1 && menuStats[0].first == 2);
    CHECK(cntSettingsCtor == 1);
    CHECK(cntPush == 1 && pushedScreen != nullptr &&
          pushedImmediate);
    std::free(pushedScreen);

    // OnStartGame playing+resumable, all slots full: StartGame.
    Reset();
    stubPlaying = true;
    MainMenuScreen::OnStartGame();
    CHECK(menuStats.size() == 1 && menuStats[0].first == 5);
    CHECK(cntPopulate == 1);
    CHECK(cntNewGame == 0);
    CHECK(cntPush == 1 && pushedImmediate);
    CHECK(ItemCount(pushedScreen) == 3);
    CHECK(std::strcmp(ItemText(pushedScreen, 0), "FES_NGA") == 0);
    CHECK(std::strcmp(ItemText(pushedScreen, 1), "FET_LG") == 0);
    CHECK(std::strcmp(ItemText(pushedScreen, 2), "FES_DEL") == 0);
    FreeItems(pushedScreen);
    std::free(pushedScreen);
    // Not playing but an empty slot: still StartGame.
    Reset();
    stubMsSlots[3] = 0;
    MainMenuScreen::OnStartGame();
    CHECK(cntNewGame == 0);
    CHECK(cntPush == 1);
    FreeItems(pushedScreen);
    std::free(pushedScreen);
    // Not playing, all full: new game + exit to game.
    Reset();
    MainMenuScreen::OnStartGame();
    CHECK(cntNewGame == 1);
    CHECK(cntPush == 0);
    CHECK(cntUnload == 1 && cntSwitchOff == 1);
    // GameToSKip=8: only slot 0 scanned.
    Reset();
    stubGameToSkip = 8;
    stubMsSlots[1] = 0;
    MainMenuScreen::OnStartGame();
    CHECK(cntNewGame == 1);
    Reset();
    stubGameToSkip = 8;
    stubMsSlots[0] = 0;
    MainMenuScreen::OnStartGame();
    CHECK(cntNewGame == 0);
    CHECK(cntPush == 1);
    FreeItems(pushedScreen);
    std::free(pushedScreen);
    // Playing but not resumable, all full: new game.
    Reset();
    stubPlaying = true;
    stubMobileMenu[0x74] = 1;
    MainMenuScreen::OnStartGame();
    CHECK(cntNewGame == 1);

    if (failures == 0)
        std::printf("test_main_menu_screen: all checks passed\n");
    return failures ? 1 : 0;
}
