// Host tests for SaveSelectScreen
// (source/game/HUD/SaveSelectScreen.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_save_select_screen.cpp
//       source/game/HUD/SaveSelectScreen.cpp
//       -o /tmp/test_save_select_screen
// Stubs for already-reversed symbols (MenuScreen, SelectScreen,
// CRGBA, CText::Get) are weak and come first, out-of-line; the
// not-yet-reversed base (CharSelectScreen, weak inert stubs in
// collision_stubs.cpp) and the remaining externals
// (Menu_PopulateSaves, GxtCharStrcpy/Strcat,
// IsSCCloudAvailable) are strong test doubles. No
// libc/std/new/delete/vtable/typeinfo stubs, and no vptr
// assertions.
#undef NDEBUG
#include "../source/game/HUD/SaveSelectScreen.h"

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
static bool cloudAvailable = false;
static int32 charRenderArg = -1;
static GxtChar textBuffer[64];

static void Encode(GxtChar* dst, const char* src) {
    while (*src)
        *dst++ = static_cast<GxtChar>(*src++);
    *dst = 0;
}
static std::string Decode(const GxtChar* src) {
    std::string out;
    while (*src)
        out += static_cast<char>(*src++);
    return out;
}

// ---- weak stubs for reversed symbols ---------------------------------------
#define WEXT(ret, name, sym, args)                                         \
    extern "C" WEAK ret name args asm(sym);                                \
    extern "C" WEAK ret name args
WEXT(GxtChar*, CTextGet, "_ZN5CText3GetEPKc",
     (void*, const char* tag)) {
    log_ += "text:";
    log_ += tag;
    log_ += ";";
    Encode(textBuffer, tag);
    return textBuffer;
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
WEAK void MenuScreen::SetPreviousScreen(MenuScreen*) {}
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
WEAK void SelectScreen::AddItem(MenuSelection*) {}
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

// ---- globals (strong data) -------------------------------------------------
uint8 stubUseCloudSaves asm("UseCloudSaves");
int32 stubMsSlots[9] asm("_ZN19CGenericGameStorage8ms_SlotsE");
GxtChar stubMsSlotFileName[9][260]
    asm("_ZN19CGenericGameStorage15ms_SlotFileNameE");
alignas(16) uint8 stubTheText[16] asm("TheText");
char stubGString[0x160] asm("gString");

// ---- strong doubles for not-yet-reversed symbols ---------------------------
// CharSelectScreen base (weak inert stubs in
// collision_stubs.cpp, hence strong here).
CharSelectScreen::CharSelectScreen(const char* title, bool withBack)
    : SelectScreen(title, withBack), curCharTex(nullptr),
      newCharTex(nullptr), charCountdown(0.0f), panelFlip(0) {
    log_ += "charCtor:";
    log_ += title;
    log_ += withBack ? "/1;" : "/0;";
}
CharSelectScreen::~CharSelectScreen() { log_ += "charDtor;"; }
void CharSelectScreen::Update(float) {}
void CharSelectScreen::Render(int x) {
    charRenderArg = x;
    log_ += "charRender" + std::to_string(x) + ";";
}
float CharSelectScreen::GetMenuLeft() { return 0.0f; }

// Free-function externals (Menu_PopulateSaves is declared in
// LoadScreen.h; the rest via asm labels).
void Menu_PopulateSaves(bool a) {
    log_ += a ? "populate1;" : "populate0;";
}
#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
EXT(void, GxtCharStrcpy, "_Z13GxtCharStrcpyPtPKt",
    (GxtChar* dst, const GxtChar* src)) {
    log_ += "cpy;";
    while ((*dst++ = *src++) != 0) {
    }
}
EXT(void, GxtCharStrcat, "_Z13GxtCharStrcatPtS_",
    (GxtChar* dst, GxtChar* src)) {
    log_ += "cat;";
    while (*dst)
        dst++;
    while ((*dst++ = *src++) != 0) {
    }
}
EXT(bool, IsSCCloudAvailable, "_Z18IsSCCloudAvailablev", ()) {
    log_ += "cloudAvail;";
    return cloudAvailable;
}

// ---- probes / helpers ------------------------------------------------------
// SaveSelection is abstract (pure HandleInput); concrete probe.
struct ProbeSelection : SaveSelectScreen::SaveSelection {
    using SaveSelection::SaveSelection;
    void HandleInput(SelectScreen*, float) override {}
};

static void Reset() {
    log_.clear();
    cloudAvailable = false;
    charRenderArg = -1;
    stubUseCloudSaves = 0;
    std::memset(stubMsSlots, 0, sizeof(stubMsSlots));
    std::memset(stubMsSlotFileName, 0, sizeof(stubMsSlotFileName));
    std::memset(stubGString, 0, sizeof(stubGString));
}
static bool ColourIs(const CRGBA& c, int r, int g, int b, int a) {
    return c.r == r && c.g == g && c.b == b && c.a == a;
}

int main() {
    // Ctor (inline, reused from LoadScreen.h): withBack true,
    // saves populated with false. Render forwards its argument
    // to CharSelectScreen::Render; IsSaveLoadDeleteScreen is
    // unconditionally true (also through the base pointer).
    Reset();
    {
        SaveSelectScreen* screen = new SaveSelectScreen("FET_SG");
        CHECK(log_ == "charCtor:FET_SG/1;populate0;");
        CHECK(screen->hasBack);
        CHECK(screen->IsSaveLoadDeleteScreen());
        MenuScreen* base = screen;
        CHECK(base->IsSaveLoadDeleteScreen());
        screen->Render(7);
        CHECK(charRenderArg == 7);
        CHECK(log_ == "charCtor:FET_SG/1;populate0;charRender7;");
        delete screen; // D0
        CHECK(log_.find("charDtor;") != std::string::npos);
    }

    // GetColor: autosave is pale yellow regardless of slot /
    // UseCloudSaves, and IsSCCloudAvailable is never asked.
    Reset();
    {
        ProbeSelection sel(true, 8);
        CHECK(ColourIs(sel.GetColor(), 255, 255, 128, 255));
        CHECK(std::strcmp(sel.tag, "") == 0);
        CHECK(log_.empty());
    }
    // Plain slots are white; cloud slots 6/7 are yellow only
    // with UseCloudSaves set (any non-zero byte), still
    // without asking IsSCCloudAvailable.
    Reset();
    {
        ProbeSelection plain(false, 5);
        ProbeSelection cloud6(false, 6);
        ProbeSelection cloud7(false, 7);
        ProbeSelection slot8(false, 8);
        CHECK(ColourIs(plain.GetColor(), 255, 255, 255, 255));
        CHECK(ColourIs(cloud6.GetColor(), 255, 255, 255, 255));
        CHECK(ColourIs(cloud7.GetColor(), 255, 255, 255, 255));
        stubUseCloudSaves = 2; // non-zero byte quirk
        CHECK(ColourIs(cloud6.GetColor(), 255, 255, 128, 255));
        CHECK(ColourIs(cloud7.GetColor(), 255, 255, 128, 255));
        CHECK(ColourIs(plain.GetColor(), 255, 255, 255, 255));
        CHECK(ColourIs(slot8.GetColor(), 255, 255, 255, 255));
        CHECK(log_.empty());
    }

    // GetTitle, occupied plain slot (ms_Slots == 0): the
    // ms_SlotFileName row itself is returned, no text lookup.
    Reset();
    Encode(stubMsSlotFileName[3], "My Save");
    {
        ProbeSelection sel(false, 3);
        GxtChar* title = sel.GetTitle();
        CHECK(title == stubMsSlotFileName[3]);
        CHECK(Decode(title) == "My Save");
        CHECK(log_.empty());
    }
    // GetTitle, empty plain slot: FEM_SL<slot+1> via gString.
    Reset();
    stubMsSlots[2] = 1;
    {
        ProbeSelection sel(false, 2);
        GxtChar* title = sel.GetTitle();
        CHECK(std::strcmp(stubGString, "FEM_SL3") == 0);
        CHECK(Decode(title) == "FEM_SL3");
        CHECK(log_ == "text:FEM_SL3;");
    }
    // Empty cloud slot without UseCloudSaves: plain FEM_SL.
    Reset();
    stubMsSlots[6] = 1;
    {
        ProbeSelection sel(false, 6);
        CHECK(Decode(sel.GetTitle()) == "FEM_SL7");
        CHECK(log_ == "text:FEM_SL7;"); // cloud never asked
    }
    // Empty cloud slot, UseCloudSaves set, service available:
    // FEM_CS<slot+1>.
    Reset();
    stubMsSlots[7] = 1;
    stubUseCloudSaves = 1;
    cloudAvailable = true;
    {
        ProbeSelection sel(false, 7);
        CHECK(Decode(sel.GetTitle()) == "FEM_CS8");
        CHECK(std::strcmp(stubGString, "FEM_CS8") == 0);
        CHECK(log_ == "cloudAvail;text:FEM_CS8;");
    }
    // Empty cloud slot, UseCloudSaves set, service down:
    // literal FEM_NC tag.
    Reset();
    stubMsSlots[6] = 1;
    stubUseCloudSaves = 1;
    cloudAvailable = false;
    {
        ProbeSelection sel(false, 6);
        CHECK(Decode(sel.GetTitle()) == "FEM_NC");
        CHECK(std::strcmp(stubGString, "FEM_NC") == 0);
        CHECK(log_ == "cloudAvail;text:FEM_NC;");
    }
    // Occupied cloud slot: filename wins, cloud never asked.
    Reset();
    stubUseCloudSaves = 1;
    Encode(stubMsSlotFileName[6], "Cloud Save");
    {
        ProbeSelection sel(false, 6);
        CHECK(sel.GetTitle() == stubMsSlotFileName[6]);
        CHECK(log_.empty());
    }

    // GetTitle, autosave occupied: "MOB_ASV" + space + name,
    // in that call order, in the shared static buffer.
    Reset();
    Encode(stubMsSlotFileName[8], "Auto Name");
    {
        ProbeSelection sel(true, 8);
        GxtChar* title = sel.GetTitle();
        CHECK(Decode(title) == "MOB_ASV Auto Name");
        CHECK(log_ == "text:MOB_ASV;cpy;cat;cat;");
        // Second autosave call overwrites the same buffer.
        stubMsSlots[8] = 1;
        GxtChar* again = sel.GetTitle();
        CHECK(again == title);
        CHECK(Decode(again) == "MOB_ASV FEM_SL9");
    }
    // Autosave empty cloud-numbered slot still goes through
    // the cloud branch for its name part.
    Reset();
    stubMsSlots[6] = 1;
    stubUseCloudSaves = 1;
    cloudAvailable = false;
    {
        ProbeSelection sel(true, 6);
        CHECK(Decode(sel.GetTitle()) == "MOB_ASV FEM_NC");
        CHECK(log_ ==
              "text:MOB_ASV;cpy;cat;cloudAvail;text:FEM_NC;cat;");
    }

    if (failures == 0)
        std::printf("test_save_select_screen: all checks passed\n");
    return failures ? 1 : 0;
}
