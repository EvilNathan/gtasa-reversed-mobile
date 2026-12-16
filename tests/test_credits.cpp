// Host tests for CCredits (reversed, not device-verified).
// Already-reversed symbols (CFont, CRGBA, CText/TheText,
// CTimer storage, CTouchInterface, CCamera, CWidgetButton,
// DefinedState2d) are weak recording stubs so the real
// definitions win when linked; the not-yet-reversed plain
// globals (gMobileMenu, TheCamera, printingCredits, RsGlobal)
// are strong inert storage.

#undef NDEBUG
#include "../source/game/Renderer/Credits.h"

#include "../source/game/Core/Text.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/Font.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- recording state ----------------------------------------------
static std::vector<std::string> g_keys;
static std::vector<int> g_printingDuringGet;
static int g_printStringCalls;
static float g_lastPrintX, g_lastPrintY;
static std::vector<CRGBA> g_colors;
static std::vector<float> g_scales;
static float g_centreSize;
static int g_background[2];
static int g_orientation, g_proportional, g_fontStyle, g_edge;
static CRGBA g_dropColor{0, 0, 0, 0};
static int g_renderFontBufferCalls;
static int g_definedStateCalls;
static int g_bordersCalls;
static void* g_widgetDrawn;
static bool g_isReleased;
static int g_isReleasedId, g_isReleasedPriority;
static uint16 g_fakeText[4] = {1, 2, 3, 0};

// ---- strong inert globals (not yet reversed) ----------------------
uint8 gMobileMenu[0xD0];
uint8 TheCamera[0x1000];
uint8 printingCredits;
struct RsGlobalView {
    void* pad;
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalView RsGlobal{nullptr, 801, 600};

// ---- weak stubs for already-reversed symbols ----------------------
__attribute__((weak)) CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
__attribute__((weak)) CRGBA::~CRGBA() {}

__attribute__((weak)) float CFont::GetHeight(bool) { return 20.0f; }
__attribute__((weak)) void CFont::SetScale(float s) {
    g_scales.push_back(s);
}
__attribute__((weak)) void CFont::SetColor(CRGBA c) {
    g_colors.push_back(c);
}
__attribute__((weak)) void CFont::PrintString(float x, float y,
                                              GxtChar*) {
    g_printStringCalls++;
    g_lastPrintX = x;
    g_lastPrintY = y;
}
__attribute__((weak)) void CFont::SetBackground(uint8 on,
                                                uint8 outline) {
    g_background[0] = on;
    g_background[1] = outline;
}
__attribute__((weak)) void CFont::SetCentreSize(float s) {
    g_centreSize = s;
}
__attribute__((weak)) void CFont::SetOrientation(uint8 o) {
    g_orientation = o;
}
__attribute__((weak)) void CFont::SetProportional(uint8 p) {
    g_proportional = p;
}
__attribute__((weak)) void CFont::SetFontStyle(uint8 s) {
    g_fontStyle = s;
}
__attribute__((weak)) void CFont::SetEdge(int8 e) { g_edge = e; }
__attribute__((weak)) void CFont::SetDropColor(CRGBA c) {
    g_dropColor = c;
}
__attribute__((weak)) void CFont::RenderFontBuffer() {
    g_renderFontBufferCalls++;
}

__attribute__((weak)) CText::CText() {}
__attribute__((weak)) CText::~CText() {}
__attribute__((weak)) CText TheText;
__attribute__((weak)) uint16* CText::Get(const char* key) {
    g_keys.emplace_back(key);
    g_printingDuringGet.push_back(printingCredits);
    return g_fakeText;
}

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;

__attribute__((weak)) bool TouchIsReleased(int32 id, void*,
                                           int32 priority)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
__attribute__((weak)) bool TouchIsReleased(int32 id, void*,
                                           int32 priority) {
    g_isReleasedId = id;
    g_isReleasedPriority = priority;
    return g_isReleased;
}
__attribute__((weak)) void* TouchWidgets[128]
    asm("_ZN15CTouchInterface10m_pWidgetsE");

__attribute__((weak)) void DefinedState2d()
    asm("_Z14DefinedState2dv");
__attribute__((weak)) void DefinedState2d() {
    g_definedStateCalls++;
}
__attribute__((weak)) void DrawBorders(void*)
    asm("_ZN7CCamera24DrawBordersForWideScreenEv");
__attribute__((weak)) void DrawBorders(void*) { g_bordersCalls++; }
__attribute__((weak)) void WidgetDraw(void* w)
    asm("_ZN13CWidgetButton4DrawEv");
__attribute__((weak)) void WidgetDraw(void* w) { g_widgetDrawn = w; }

static void Reset() {
    g_keys.clear();
    g_printingDuringGet.clear();
    g_colors.clear();
    g_scales.clear();
    g_printStringCalls = 0;
    g_renderFontBufferCalls = 0;
    g_definedStateCalls = 0;
    g_bordersCalls = 0;
    g_widgetDrawn = nullptr;
    g_isReleased = false;
    std::memset(gMobileMenu, 0, sizeof(gMobileMenu));
    std::memset(TheCamera, 0, sizeof(TheCamera));
    std::memset(TouchWidgets, 0, sizeof(TouchWidgets));
    printingCredits = 0;
    RsGlobal.maximumWidth = 801;
    RsGlobal.maximumHeight = 600;
    CCredits::bCreditsGoing = false;
    CCredits::CreditsStartTime = 0;
    CTimer::m_snTimeInMilliseconds = 0;
}

int main() {
    // Start/Stop
    Reset();
    CTimer::m_snTimeInMilliseconds = 123456;
    CCredits::Start();
    CHECK(CCredits::bCreditsGoing);
    CHECK(CCredits::CreditsStartTime == 123456);
    CCredits::Stop();
    CHECK(!CCredits::bCreditsGoing);

    // PrintCreditSpace: line += scale * 25, truncated
    uint32 line = 10;
    CCredits::PrintCreditSpace(1.5f, line);
    CHECK(line == 47); // 10 + 37.5 -> 47
    CCredits::PrintCreditSpace(0.5f, line);
    CHECK(line == 59); // 47 + 12.5 -> 59

    // PrintCreditText visible: y = 600 + 100 - 200 = 500
    Reset();
    line = 100;
    CCredits::PrintCreditText(999.0f, 1.1f, g_fakeText, line,
                              200.0f, true);
    CHECK(g_printStringCalls == 2);
    CHECK(g_scales.size() == 1);
    CHECK_F(g_scales[0], 1.1f);
    CHECK(g_colors.size() == 2);
    CHECK(g_colors[0].r == 0 && g_colors[0].a == 255);
    CHECK(g_colors[1].r == 255 && g_colors[1].g == 255 &&
          g_colors[1].b == 255);
    // foreground at (801/2 - 1, y - 1) = (399, 499)
    CHECK_F(g_lastPrintX, 399.0f);
    CHECK_F(g_lastPrintY, 499.0f);
    CHECK(line == 122); // 100 + 1.1*20

    // Grey foreground when not highlighted
    Reset();
    line = 100;
    CCredits::PrintCreditText(0.0f, 0.78f, g_fakeText, line,
                              200.0f, false);
    CHECK(g_colors.size() == 2 && g_colors[1].r == 210);
    CHECK(line == 115); // 100 + 15.6 -> 115

    // Off-screen below (y == height, strict) and above
    // (y == -height, strict): no draw, line still advances
    Reset();
    line = 0;
    CCredits::PrintCreditText(0.0f, 1.0f, g_fakeText, line, 0.0f,
                              false);
    CHECK(g_printStringCalls == 0);
    CHECK(line == 20);
    line = 0;
    CCredits::PrintCreditText(0.0f, 1.0f, g_fakeText, line,
                              620.0f, false); // y = -20
    CHECK(g_printStringCalls == 0);
    CHECK(line == 20);

    // Update: gated by menu state, stops on widget release
    Reset();
    CCredits::bCreditsGoing = true;
    g_isReleased = true;
    *reinterpret_cast<int32*>(gMobileMenu + 0x24) = 1;
    CCredits::Update();
    CHECK(CCredits::bCreditsGoing);
    *reinterpret_cast<int32*>(gMobileMenu + 0x24) = 0;
    *reinterpret_cast<void**>(gMobileMenu + 0x30) = gMobileMenu;
    CCredits::Update();
    CHECK(CCredits::bCreditsGoing);
    *reinterpret_cast<void**>(gMobileMenu + 0x30) = nullptr;
    CCredits::Update();
    CHECK(!CCredits::bCreditsGoing);
    CHECK(g_isReleasedId == 41 && g_isReleasedPriority == 2);

    // Render: no-op while menu open / not going
    Reset();
    CCredits::Render();
    CHECK(g_keys.empty());
    CCredits::bCreditsGoing = true;
    *reinterpret_cast<int32*>(gMobileMenu + 0x24) = 2;
    CCredits::Render();
    CHECK(g_keys.empty());

    // Full RenderCredits through Render: 616 entries in order,
    // printingCredits set during, cleared after; font setup;
    // borders + skip widget drawn; huge elapsed ends credits.
    Reset();
    CCredits::bCreditsGoing = true;
    CCredits::CreditsStartTime = 0;
    CTimer::m_snTimeInMilliseconds = 100000000; // scroll huge
    TheCamera[0x43] = 1;
    TouchWidgets[41] = gMobileMenu;
    CCredits::Render();
    CHECK(g_keys.size() == 616);
    CHECK(g_keys[0] == "CRED000");
    CHECK(g_keys[1] == "CRED001");
    CHECK(g_keys[96] == "CRED088"); // x20-reused key
    CHECK(g_keys[266] == "CRED279");
    CHECK(g_keys[615] == "CRED716");
    for (int v : g_printingDuringGet) CHECK(v == 1);
    CHECK(printingCredits == 0);
    CHECK(g_definedStateCalls == 1);
    CHECK(g_background[0] == 0 && g_background[1] == 0);
    CHECK_F(g_centreSize, 801.0f * 0.92f);
    CHECK(g_orientation == 0 && g_proportional == 1 &&
          g_fontStyle == 1 && g_edge == 0);
    CHECK(g_dropColor.r == 0 && g_dropColor.a == 255);
    CHECK(g_renderFontBufferCalls == 1);
    CHECK(g_bordersCalls == 1);
    CHECK(g_widgetDrawn == gMobileMenu);
    CHECK(!CCredits::bCreditsGoing); // scrolled past the end
    CHECK(g_printStringCalls == 0);  // everything above screen

    // Mid-scroll: some entries visible, credits keep going,
    // no borders/widget when absent.
    Reset();
    CCredits::bCreditsGoing = true;
    CTimer::m_snTimeInMilliseconds = 23 * 300; // scroll = 300
    CCredits::Render();
    CHECK(g_keys.size() == 616);
    CHECK(g_printStringCalls > 0);
    CHECK(CCredits::bCreditsGoing);
    CHECK(g_bordersCalls == 0);
    CHECK(g_widgetDrawn == nullptr);
    // First visible entry is highlighted white (CRED000 area
    // scrolled: line 0, y = 300) with scale 1.1.
    CHECK(!g_scales.empty());
    CHECK_F(g_scales[0], 1.1f);

    if (failures == 0) std::printf("test_credits OK\n");
    return failures ? 1 : 0;
}
