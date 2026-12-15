// Host tests for AudioScreen
// (source/game/HUD/AudioScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_audio_screen.cpp
//       source/game/HUD/AudioScreen.cpp
//       -o /tmp/test_audio_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// MobileMenu, CAudioEngine, TextureDatabaseRuntime, CRGBA) are
// weak and come first; not-yet-reversed CharSelectScreen,
// Menu_ApplyAudioSettings and RwTextureDestroy are strong test
// doubles. No libc/std/new/delete/vtable/typeinfo stubs.
#include "../source/game/HUD/AudioScreen.h"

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
static const char* lastCharTitle;
static bool lastCharBack;
static int cntCharUpdate, cntCharRender, cntRemoveTop, cntApply;
static int cntSelectRestore, cntSettingHandle, cntDestroyTex;
static int lastRetune, lastStartStation, lastStartArg, lastReport;
static float lastReportA, lastReportB;
static void* lastSetPreviousThis;
static MenuScreen* lastSetPreviousArg;
static std::string texNames;
static RwTexture stubTextures[16];
static int nextTex;
struct SpriteCall {
    RwTexture* tex;
    CRGBA colour;
    CVector2D a, b;
    bool keepAlpha;
} spriteCalls[16];
static int cntSprite;
struct QuadCall {
    CVector2D a, b;
    CRGBA colours[4];
} quadCalls[8];
static int cntQuad;

// ---- globals (weak: already-reversed data) ---------------------------------
WEAK alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
WEAK int32 stubLastDevice asm("lastDevice");
WEAK alignas(16) uint8 stubMobileMenu[sizeof(MobileMenu)]
    asm("gMobileMenu");
WEAK MobileSettingsEntry stubSettings[MS_MAX]
    asm("_ZN14MobileSettings8settingsE");

// ---- weak stubs for already-reversed symbols -------------------------------
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args

WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK MenuScreen::MenuScreen(bool hasBack_)
    : arrowTex(nullptr), opacity(0.0f), hasBack(hasBack_) {}
WEAK MenuScreen::~MenuScreen() {}
WEAK void MenuScreen::Update(float) {}
WEAK void MenuScreen::Render(int) {}
WEAK void MenuScreen::GainedFocus() {}
WEAK void MenuScreen::SetPreviousScreen(MenuScreen* prev) {
    lastSetPreviousThis = this;
    lastSetPreviousArg = prev;
}
WEAK bool MenuScreen::IsFlowScreen() { return false; }
WEAK bool MenuScreen::IsPauseScreen() { return false; }
WEAK bool MenuScreen::IsSaveLoadDeleteScreen() { return false; }
WEAK void MenuScreen::OnBack() {}
WEAK void MenuScreen::DrawBack(bool) {}
WEAK bool MenuScreen::IsFlow() { return false; }

WEAK SelectScreen::~SelectScreen() {
    for (uint32 i = 0; i < items.numEntries; i++)
        delete items.dataPtr[i];
    std::free(items.dataPtr);
    std::free(selected.dataPtr);
}
WEAK void SelectScreen::AddItem(MenuSelection* item) {
    if (items.numAlloced < items.numEntries + 1) {
        items.numAlloced = items.numEntries + 4;
        items.dataPtr = static_cast<MenuSelection**>(std::realloc(
            items.dataPtr, items.numAlloced * sizeof(MenuSelection*)));
    }
    items.dataPtr[items.numEntries++] = item;
    if (selected.numAlloced < selected.numEntries + 1) {
        selected.numAlloced = selected.numEntries + 4;
        selected.dataPtr = static_cast<float*>(std::realloc(
            selected.dataPtr, selected.numAlloced * sizeof(float)));
    }
    selected.dataPtr[selected.numEntries++] = 0.0f;
}
WEAK void SelectScreen::OnRestoreDefaults(SelectScreen*, int32) {
    cntSelectRestore++;
    log_ += "restore;";
}
WEAK void SelectScreen::Update(float) {}
WEAK void SelectScreen::Render(int) {}
WEAK float SelectScreen::GetMenuLeft() { return 0.0f; }
WEAK float SelectScreen::GetMenuRight() { return 640.0f; }
WEAK bool SelectScreen::LoopSelections() { return true; }
WEAK float SelectScreen::GetScrollY() { return 0.0f; }
WEAK float SelectScreen::GetStartY() { return 70.0f; }
WEAK float SelectScreen::GetYSize(int) { return 10.0f; }
WEAK float SelectScreen::GetEndY() { return 430.0f; }
WEAK CRect SelectScreen::GetScissorRect() { return CRect(); }
WEAK bool SelectScreen::IsScrolling() { return false; }
WEAK SelectScreen::MenuSelection::~MenuSelection() {}
WEAK void SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D,
                                              CVector2D, float) {}
WEAK float SelectScreen::MenuSelection::GetTextPercent() { return 0.0f; }
WEAK CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA(255, 255, 255, 255);
}
WEAK GxtChar* SelectScreen::MenuSelection::GetTitle() { return nullptr; }
WEAK void SelectScreen::MenuSelection::SetDefault() {}
WEAK void SelectScreen::MenuSelection::Deselected() {}
WEAK void SelectScreen::ActionSelection::HandleInput(SelectScreen*,
                                                     float) {}
WEAK float SelectScreen::ActionSelection::GetTextPercent() {
    return 0.0f;
}
WEAK void SelectScreen::SettingSelection::Render(SelectScreen*,
                                                 CVector2D, CVector2D,
                                                 float) {}
WEAK void SelectScreen::SettingSelection::HandleInput(SelectScreen*,
                                                      float) {
    cntSettingHandle++;
}
WEAK void SelectScreen::SettingSelection::SetDefault() {}
WEAK void SelectScreen::SettingSelection::Deselected() {}

WEXT(void, MenuScreenDrawSprite,
     "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b",
     (void*, RwTexture* tex, CRGBA* colour, CVector2D a, CVector2D b,
      bool keepAlpha)) {
    if (cntSprite < 16)
        spriteCalls[cntSprite] = {tex, *colour, a, b, keepAlpha};
    cntSprite++;
}
WEXT(void, MenuScreenDrawQuad,
     "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA",
     (void*, CVector2D a, CVector2D b, CRGBA* colours)) {
    if (cntQuad < 8) {
        quadCalls[cntQuad].a = a;
        quadCalls[cntQuad].b = b;
        for (int i = 0; i < 4; i++)
            quadCalls[cntQuad].colours[i] = colours[i];
    }
    cntQuad++;
    // Simulate DrawQuad's in-place alpha scaling (opacity 0.5)
    // so array reuse across calls is observable.
    for (int i = 0; i < 4; i++)
        colours[i].a = static_cast<uint8>(colours[i].a / 2);
}
WEXT(void, MobileMenuRemoveTopScreen,
     "_ZN10MobileMenu15RemoveTopScreenEbb", (void*, bool, bool)) {
    cntRemoveTop++;
    log_ += "remove;";
}
WEXT(void, CAudioEngineStartRadio, "_ZN12CAudioEngine10StartRadioEaa",
     (void*, int8 station, int8 a)) {
    lastStartStation = station;
    lastStartArg = a;
    log_ += "start;";
}
WEXT(void, CAudioEngineService, "_ZN12CAudioEngine7ServiceEv",
     (void*)) {
    log_ += "service;";
}
WEXT(void, CAudioEngineStopRadio,
     "_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh",
     (void*, void*, bool)) {
    log_ += "stop;";
}
WEXT(void, CAudioEngineRetuneRadio, "_ZN12CAudioEngine11RetuneRadioEa",
     (void*, int8 station)) {
    lastRetune = station;
    log_ += "retune;";
}
WEXT(void, CAudioEngineReportFrontendAudioEvent,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float a, float b)) {
    lastReport = event;
    lastReportA = a;
    lastReportB = b;
    log_ += "report;";
}
WEXT(void*, TextureDatabaseGetDatabase,
     "_ZN22TextureDatabaseRuntime11GetDatabaseEPKc",
     (const char* name)) {
    texNames += "db:";
    texNames += name;
    texNames += ";";
    return nullptr;
}
WEXT(void, TextureDatabaseRegister,
     "_ZN22TextureDatabaseRuntime8RegisterEPS_", (void*)) {
    texNames += "register;";
}
WEXT(RwTexture*, TextureDatabaseGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
     (const char* name)) {
    texNames += name;
    texNames += ";";
    return &stubTextures[nextTex++ & 15];
}

// ---- strong stubs for not-yet-reversed symbols -----------------------------
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    lastCharTitle = title;
    lastCharBack = withBack;
}
CharSelectScreen::~CharSelectScreen() {}
void CharSelectScreen::Update(float) { cntCharUpdate++; }
void CharSelectScreen::Render(int) { cntCharRender++; }
float CharSelectScreen::GetMenuLeft() { return 20.0f; }

EXT(void, MenuApplyAudioSettings, "_Z23Menu_ApplyAudioSettingsv",
    ()) {
    cntApply++;
    log_ += "apply;";
}
EXT(void, RwTextureDestroy, "_Z16RwTextureDestroyP9RwTexture",
    (RwTexture*)) {
    cntDestroyTex++;
}

// ---- tests -----------------------------------------------------------------
struct AudioProbe : AudioScreen {
    using SelectScreen::items;
    using SelectScreen::renderLastAtBottom;
};

int main() {
    for (int i = 0; i < MS_MAX; i++) {
        stubSettings[i].name = "TAG";
        stubSettings[i].value = 0;
    }
    stubSettings[MS_DefaultStation].value = 3;
    std::memset(stubTextures, 0, sizeof(stubTextures));

    // Ctor: items, order, radio startup sequence.
    AudioScreen* screen = new AudioScreen();
    AudioProbe* probe = static_cast<AudioProbe*>(screen);
    CHECK(lastCharTitle && std::strcmp(lastCharTitle, "FEH_AUD") == 0);
    CHECK(lastCharBack);
    CHECK(probe->renderLastAtBottom);
    CHECK(probe->items.numEntries == 7);
    const int wantSetting[5] = {MS_SFXVolume, MS_MusicVolume, MS_HRTF,
                                MS_Autotune, MS_DefaultStation};
    for (int i = 0; i < 5; i++) {
        auto* item = static_cast<SelectScreen::SettingSelection*>(
            probe->items.dataPtr[i]);
        CHECK(item->forSetting == wantSetting[i]);
    }
    auto* radio = static_cast<AudioScreen::RadioSelection*>(
        probe->items.dataPtr[5]);
    CHECK(radio->forSetting == MS_DefaultStation);
    CHECK(radio->radioTex[11] == nullptr);
    for (int i = 0; i < 11; i++) {
        CHECK(radio->radioTex[i] == &stubTextures[i]);
        CHECK(stubTextures[i].refCount == 1);
    }
    CHECK(texNames ==
          "db:txd;register;radio_playback;radio_krose;radio_KDST;"
          "radio_bounce;radio_SFUR;radio_RLS;radio_RADIOX;radio_csr;"
          "radio_kjah;radio_mastersounds;radio_WCTR;");
    auto* action = static_cast<SelectScreen::ActionSelection*>(
        probe->items.dataPtr[6]);
    CHECK(std::strcmp(action->tag, "MOB_RTD") == 0);
    CHECK(action->OnSelect == &AudioScreen::OnRestoreDefaults);
    CHECK(action->data == 0);
    CHECK(log_ == "start;service;stop;service;retune;");
    CHECK(lastStartStation == 3 && lastStartArg == 0);
    CHECK(lastRetune == 3);

    // Update/Render delegate to CharSelectScreen.
    screen->Update(0.1f);
    screen->Render(0);
    CHECK(cntCharUpdate == 1 && cntCharRender == 1);

    // RadioSelection::Render geometry/alphas/highlight quads.
    radio->Render(screen, CVector2D(20.0f, 100.0f),
                  CVector2D(598.0f, 60.0f), 0.25f);
    CHECK_F(radio->ul.x, 19.0f);
    CHECK_F(radio->ul.y, 105.0f);
    CHECK_F(radio->lr.x, 619.0f);
    CHECK_F(radio->lr.y, 155.0f);
    CHECK(cntSprite == 11);
    for (int i = 0; i < 11; i++) {
        CHECK(spriteCalls[i].tex == radio->radioTex[i]);
        CHECK(spriteCalls[i].colour.a == (i == 2 ? 0 : 115));
        CHECK_F(spriteCalls[i].a.x, 19.0f + 50.0f * i);
        CHECK_F(spriteCalls[i].b.x, 69.0f + 50.0f * i);
        CHECK_F(spriteCalls[i].a.y, 105.0f);
        CHECK_F(spriteCalls[i].b.y, 155.0f);
        CHECK(!spriteCalls[i].keepAlpha);
    }
    CHECK(cntQuad == 5);
    // Gradient quad over the selected cell (i = 2, x = 119).
    CHECK_F(quadCalls[0].a.x, 119.0f);
    CHECK_F(quadCalls[0].b.x, 169.0f);
    CHECK(quadCalls[0].colours[0].a == 0);
    CHECK(quadCalls[0].colours[2].r == 240);
    CHECK(quadCalls[0].colours[2].a == 96);
    // Border edges: top, bottom, left, right; alpha compounds
    // 128 -> 64 -> 32 -> 16 through the reused array.
    CHECK_F(quadCalls[1].a.x, 120.0f);
    CHECK_F(quadCalls[1].a.y, 105.0f);
    CHECK_F(quadCalls[1].b.x, 168.0f);
    CHECK_F(quadCalls[1].b.y, 105.75f);
    CHECK_F(quadCalls[2].a.y, 154.25f);
    CHECK_F(quadCalls[2].b.y, 155.0f);
    CHECK_F(quadCalls[3].a.x, 119.0f);
    CHECK_F(quadCalls[3].b.x, 120.0f);
    CHECK_F(quadCalls[4].a.x, 168.0f);
    CHECK_F(quadCalls[4].b.x, 169.0f);
    CHECK(quadCalls[1].colours[0].a == 128);
    CHECK(quadCalls[2].colours[0].a == 64);
    CHECK(quadCalls[3].colours[0].a == 32);
    CHECK(quadCalls[4].colours[0].a == 16);

    // HandleInput: delegate while pointerState != 0.
    gMobileMenu.pointerState[0] = OSPointerState_1;
    radio->HandleInput(screen, 0.1f);
    CHECK(cntSettingHandle == 1);
    // Click picks station 5.
    gMobileMenu.pointerState[0] = OSPointerState_0;
    log_.clear();
    gMobileMenu.pointerCoords[0] =
        CVector2D(19.0f + 4.5f * 50.0f, 130.0f);
    radio->HandleInput(screen, 0.1f);
    CHECK(stubSettings[MS_DefaultStation].value == 5);
    CHECK(lastRetune == 5);
    CHECK(log_ == "retune;");
    // Current station, station 12 zone and outside are ignored.
    log_.clear();
    radio->HandleInput(screen, 0.1f);
    gMobileMenu.pointerCoords[0] =
        CVector2D(19.0f + 11.5f * 50.0f, 130.0f);
    radio->HandleInput(screen, 0.1f);
    gMobileMenu.pointerCoords[0] = CVector2D(0.0f, 130.0f);
    radio->HandleInput(screen, 0.1f);
    gMobileMenu.pointerCoords[0] = CVector2D(200.0f, 200.0f);
    radio->HandleInput(screen, 0.1f);
    CHECK(stubSettings[MS_DefaultStation].value == 5);
    CHECK(log_.empty());

    // OnRestoreDefaults: base, apply, retune current station.
    log_.clear();
    AudioScreen::OnRestoreDefaults(screen, 7);
    CHECK(cntSelectRestore == 1);
    CHECK(log_ == "restore;apply;retune;");
    CHECK(lastRetune == 5);

    // OnBack with a 2-screen stack.
    MenuScreen below(false), top(false);
    MenuScreen* stackData[2] = {&below, &top};
    uint32 numEntries = 2;
    std::memcpy(reinterpret_cast<uint8*>(&gMobileMenu) + 0x24,
                &numEntries, sizeof(numEntries));
    MenuScreen** stackPtr = stackData;
    std::memcpy(reinterpret_cast<uint8*>(&gMobileMenu) + 0x28,
                &stackPtr, sizeof(stackPtr));
    log_.clear();
    screen->OnBack();
    CHECK(lastSetPreviousThis == &below);
    CHECK(lastSetPreviousArg == &top);
    CHECK(cntRemoveTop == 1);
    CHECK(log_ == "remove;stop;report;apply;");
    CHECK(lastReport == 35);
    CHECK_F(lastReportA, 0.0f);
    CHECK_F(lastReportB, 1.0f);
    // OnBack with a short stack skips SetPreviousScreen.
    lastSetPreviousThis = nullptr;
    numEntries = 1;
    std::memcpy(reinterpret_cast<uint8*>(&gMobileMenu) + 0x24,
                &numEntries, sizeof(numEntries));
    screen->OnBack();
    CHECK(lastSetPreviousThis == nullptr);

    // Deleting the screen destroys the 11 radio textures.
    delete screen;
    CHECK(cntDestroyTex == 11);

    // Station > 12: ctor does not touch the radio.
    stubSettings[MS_DefaultStation].value = 13;
    log_.clear();
    AudioScreen* screen2 = new AudioScreen();
    CHECK(log_.empty());
    delete screen2;
    CHECK(cntDestroyTex == 22);

    if (failures == 0)
        std::printf("all audio_screen tests passed\n");
    return failures ? 1 : 0;
}
