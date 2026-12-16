// Host tests for SettingsScreen
// (source/game/HUD/SettingsScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_settings_screen.cpp
//       source/game/HUD/SettingsScreen.cpp
//       -o /tmp/test_settings_screen
// Stubs for already-reversed symbols (MenuScreen, FlowScreen,
// MobileMenu::RemoveTopScreen, AudioScreen,
// TextureDatabaseRuntime) are weak and come first; the rest
// are strong test doubles (several have weak inert stubs in
// collision_stubs.cpp). No libc/std/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/SettingsScreen.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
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
static std::string log_;
static bool flowCtorArgs[2];
static MenuScreen* pushedScreen = nullptr;
static bool pushedImmediate = true;
static void* ctorMem = nullptr;
static void* removeSelf = nullptr;
static bool removeArgs[2] = {true, true};
static RwTexture stubTex;
static std::vector<std::string> texNames;

#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
     (const char* name)) {
    texNames.emplace_back(name);
    return &stubTex;
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb",
     (void* self, bool onlyTop, bool keepPending)) {
    removeSelf = self;
    removeArgs[0] = onlyTop;
    removeArgs[1] = keepPending;
    log_ += "remove";
    log_ += onlyTop ? '1' : '0';
    log_ += keepPending ? '1' : '0';
    log_ += ';';
}
WEXT(void, AudioScreenCtor, "_ZN11AudioScreenC2Ev", (void* mem)) {
    ctorMem = mem;
    *static_cast<uint8*>(mem) = 4;
    log_ += "ctorAudio;";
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
    log_ += immediate ? "push1;" : "push0;";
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
WEAK FlowScreen::~FlowScreen() { std::free(items.dataPtr); }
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

// ---- globals (strong data; weak inert copy exists in
// collision_stubs.cpp) ------------------------------------------------------
alignas(16) uint8 stubMobileMenu[0xD0] asm("gMobileMenu");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(void, AddMenuStat, "_Z11AddMenuStat8MenuStati",
    (int32 stat, int32 value)) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "stat%d=%d;", stat, value);
    log_ += buf;
}
EXT(void, MenuSaveSettings, "_Z17Menu_SaveSettingsv", ()) {
    log_ += "save;";
}
EXT(void, ControlsScreenCtor, "_ZN14ControlsScreenC2Ev",
    (void* mem)) {
    ctorMem = mem;
    *static_cast<uint8*>(mem) = 1;
    log_ += "ctorControls;";
}
EXT(void, GameScreenCtor, "_ZN10GameScreenC2Ev", (void* mem)) {
    ctorMem = mem;
    *static_cast<uint8*>(mem) = 2;
    log_ += "ctorGame;";
}
EXT(void, DisplayScreenCtor, "_ZN13DisplayScreenC2Ev",
    (void* mem)) {
    ctorMem = mem;
    *static_cast<uint8*>(mem) = 3;
    log_ += "ctorDisplay;";
}
EXT(void, LanguageScreenCtor, "_ZN14LanguageScreenC2Ev",
    (void* mem)) {
    ctorMem = mem;
    *static_cast<uint8*>(mem) = 5;
    log_ += "ctorLanguage;";
}

// ---- helpers ---------------------------------------------------------------
struct SettingsShell : SettingsScreen {
    using FlowScreen::isPauseScreen;
    using FlowScreen::items;
    using MenuScreen::hasBack;
};

struct FakeScreen : MenuScreen {
    int id;
    FakeScreen(int id_) : MenuScreen(true), id(id_) {}
    void Render(int) override {}
    void SetPreviousScreen(MenuScreen* prev) override {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "setprev%d<-%d;", id,
                      static_cast<FakeScreen*>(prev)->id);
        log_ += buf;
    }
};

static void SetStack(MenuScreen** data, uint32 numEntries) {
    std::memset(stubMobileMenu, 0, sizeof(stubMobileMenu));
    *reinterpret_cast<uint32*>(stubMobileMenu + 0x24) = numEntries;
    *reinterpret_cast<MenuScreen***>(stubMobileMenu + 0x28) = data;
}

int main() {
    CHECK(sizeof(SettingsScreen) == 0x78);

    // Ctor: FlowScreen(true, false) + five items in order.
    stubTex.refCount = 0;
    texNames.clear();
    {
        SettingsShell screen;
        CHECK(flowCtorArgs[0] == true);
        CHECK(flowCtorArgs[1] == false);
        CHECK(screen.hasBack == true);
        CHECK(screen.isPauseScreen == false);
        CHECK(screen.items.numEntries == 5);
        const char* tags[5] = {"FEC_RED", "FEH_LOA", "FEO_DIS",
                               "FEO_AUD", "FEO_LAN"};
        void (*callbacks[5])() = {
            &SettingsScreen::OnAdjustControls,
            &SettingsScreen::OnGameOptions,
            &SettingsScreen::OnDisplayOptions,
            &SettingsScreen::OnSoundOptions,
            &SettingsScreen::OnLanguageOptions};
        for (int i = 0; i < 5; i++) {
            const auto& item = screen.items.dataPtr[i];
            CHECK(std::strcmp(item.text, tags[i]) == 0);
            CHECK(item.selected == callbacks[i]);
            CHECK(item.itemTex == &stubTex);
        }
        CHECK(stubTex.refCount == 5);
        const char* icons[5] = {"menu_maincontrols",
                                "menu_mainsettings",
                                "menu_maindisplay",
                                "menu_mainaudio",
                                "menu_mainlanguage"};
        CHECK(texNames.size() == 5);
        for (int i = 0; i < 5 && i < (int)texNames.size(); i++)
            CHECK(texNames[i] == icons[i]);
    }

    // On* handlers: stat, sub-screen ctor, non-immediate push.
    struct HandlerCase {
        void (*fn)();
        const char* log;
        uint8 marker;
    };
    const HandlerCase cases[5] = {
        {&SettingsScreen::OnAdjustControls,
         "stat9=1;ctorControls;push0;", 1},
        {&SettingsScreen::OnGameOptions,
         "stat10=1;ctorGame;push0;", 2},
        {&SettingsScreen::OnDisplayOptions,
         "stat11=1;ctorDisplay;push0;", 3},
        {&SettingsScreen::OnSoundOptions,
         "stat12=1;ctorAudio;push0;", 4},
        {&SettingsScreen::OnLanguageOptions,
         "stat13=1;ctorLanguage;push0;", 5},
    };
    for (const auto& c : cases) {
        log_.clear();
        pushedScreen = nullptr;
        pushedImmediate = true;
        ctorMem = nullptr;
        c.fn();
        CHECK(log_ == c.log);
        CHECK(pushedScreen != nullptr);
        CHECK(pushedScreen == ctorMem);
        CHECK(pushedImmediate == false);
        CHECK(*reinterpret_cast<uint8*>(pushedScreen) == c.marker);
        operator delete(pushedScreen);
    }

    // OnBack: save first, link previous, remove top.
    {
        SettingsShell screen;
        FakeScreen a(0), b(1), c(2);
        MenuScreen* stack[3] = {&a, &b, &c};

        log_.clear();
        SetStack(stack, 3);
        screen.OnBack();
        CHECK(log_ == "save;setprev1<-2;remove00;");
        CHECK(removeSelf == stubMobileMenu);
        CHECK(removeArgs[0] == false && removeArgs[1] == false);

        log_.clear();
        SetStack(stack, 1);
        screen.OnBack();
        CHECK(log_ == "save;remove00;");

        log_.clear();
        SetStack(stack, 0);
        screen.OnBack();
        CHECK(log_ == "save;remove00;");
    }

    if (failures == 0)
        std::printf("test_settings_screen: all checks passed\n");
    return failures ? 1 : 0;
}
