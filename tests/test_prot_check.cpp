// Host tests for ProtCheck.cpp (win/protCheck.cpp, 5
// functions). Externals (CRGBA ctor, CFont statics,
// AsciiToGxtChar, RwEngineInstance) are already reversed
// elsewhere, so the stubs below are weak and recording
// (out-of-line, so the real TUs win when linked into
// gtarev); sprintf is libc, used for real. No
// libm/std:: container/global new/delete or vtable/typeinfo
// stubs.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_prot_check.cpp source/game/Core/ProtCheck.cpp
//       -o /tmp/test_prot_check
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/ProtCheck.h"

// --- recording state -------------------------------------------
struct Event {
    char kind[24];
    float x;
    float y;
    int32 a;
    int32 b;
    int32 c;
    int32 d;
    char text[32];
};
static Event events[256];
static int eventCount = 0;

static void Record(const char* kind, float x, float y, int32 a,
                   int32 b, int32 c, int32 d, const char* text) {
    Event& e = events[eventCount++];
    std::strncpy(e.kind, kind, sizeof(e.kind) - 1);
    e.kind[sizeof(e.kind) - 1] = '\0';
    e.x = x;
    e.y = y;
    e.a = a;
    e.b = b;
    e.c = c;
    e.d = d;
    std::size_t len = std::strlen(text);
    if (len > sizeof(e.text) - 1) len = sizeof(e.text) - 1;
    std::memcpy(e.text, text, len);
    e.text[len] = '\0';
}

// CRGBA layout mirror (size 4, r/g/b/a) for the stubs.
struct CRGBAStub {
    uint8 r, g, b, a;
};

// --- weak stubs: already reversed ------------------------------
// CRGBA::CRGBA(uint8, uint8, uint8, uint8)
extern "C" __attribute__((weak)) void
stub_CRGBACtor(CRGBAStub* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
extern "C" __attribute__((weak)) void
stub_CRGBACtor(CRGBAStub* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    self->r = r;
    self->g = g;
    self->b = b;
    self->a = a;
}

// CFont::SetColor(CRGBA) — by invisible reference.
extern "C" __attribute__((weak)) void
stub_SetColor(const CRGBAStub* colour) asm("_ZN5CFont8SetColorE5CRGBA");
extern "C" __attribute__((weak)) void
stub_SetColor(const CRGBAStub* colour) {
    Record("SetColor", 0, 0, colour->r, colour->g, colour->b,
           colour->a, "");
}

// CFont::SetDropColor(CRGBA) — by invisible reference.
extern "C" __attribute__((weak)) void
stub_SetDropColor(const CRGBAStub* colour)
    asm("_ZN5CFont12SetDropColorE5CRGBA");
extern "C" __attribute__((weak)) void
stub_SetDropColor(const CRGBAStub* colour) {
    Record("SetDropColor", 0, 0, colour->r, colour->g, colour->b,
           colour->a, "");
}

// CFont::SetFontStyle(uint8)
extern "C" __attribute__((weak)) void stub_SetFontStyle(uint8 style)
    asm("_ZN5CFont12SetFontStyleEh");
extern "C" __attribute__((weak)) void stub_SetFontStyle(uint8 style) {
    Record("SetFontStyle", 0, 0, style, 0, 0, 0, "");
}

// CFont::SetScale(float)
extern "C" __attribute__((weak)) void stub_SetScale(float scale)
    asm("_ZN5CFont8SetScaleEf");
extern "C" __attribute__((weak)) void stub_SetScale(float scale) {
    Record("SetScale", scale, 0, 0, 0, 0, 0, "");
}

// CFont::SetEdge(int8)
extern "C" __attribute__((weak)) void stub_SetEdge(int8 amount)
    asm("_ZN5CFont7SetEdgeEa");
extern "C" __attribute__((weak)) void stub_SetEdge(int8 amount) {
    Record("SetEdge", 0, 0, amount, 0, 0, 0, "");
}

// CFont::SetProportional(uint8)
extern "C" __attribute__((weak)) void stub_SetProportional(uint8 on)
    asm("_ZN5CFont15SetProportionalEh");
extern "C" __attribute__((weak)) void stub_SetProportional(uint8 on) {
    Record("SetProportional", 0, 0, on, 0, 0, 0, "");
}

// CFont::SetWrapx(float)
extern "C" __attribute__((weak)) void stub_SetWrapx(float wrap)
    asm("_ZN5CFont8SetWrapxEf");
extern "C" __attribute__((weak)) void stub_SetWrapx(float wrap) {
    Record("SetWrapx", wrap, 0, 0, 0, 0, 0, "");
}

// CFont::SetRightJustifyWrap(float)
extern "C" __attribute__((weak)) void
stub_SetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
extern "C" __attribute__((weak)) void
stub_SetRightJustifyWrap(float wrap) {
    Record("SetRightJustifyWrap", wrap, 0, 0, 0, 0, 0, "");
}

// CFont::SetOrientation(uint8)
extern "C" __attribute__((weak)) void stub_SetOrientation(uint8 o)
    asm("_ZN5CFont14SetOrientationEh");
extern "C" __attribute__((weak)) void stub_SetOrientation(uint8 o) {
    Record("SetOrientation", 0, 0, o, 0, 0, 0, "");
}

// AsciiToGxtChar(const char*, uint16*): widening copy + NUL.
extern "C" __attribute__((weak)) void
stub_AsciiToGxtChar(const char* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
extern "C" __attribute__((weak)) void
stub_AsciiToGxtChar(const char* ascii, uint16* gxt) {
    while (*ascii != '\0') {
        *gxt++ = static_cast<uint8>(*ascii++);
    }
    *gxt = 0;
}

// CFont::PrintString(float, float, uint16*)
extern "C" __attribute__((weak)) void
stub_PrintString(float x, float y, uint16* str)
    asm("_ZN5CFont11PrintStringEffPt");
extern "C" __attribute__((weak)) void
stub_PrintString(float x, float y, uint16* str) {
    char text[32];
    int32 i = 0;
    while (str[i] != 0 && i < 31) {
        text[i] = static_cast<char>(str[i]);
        ++i;
    }
    text[i] = '\0';
    Record("PrintString", x, y, 0, 0, 0, 0, text);
}

// RwEngineInstance: fake engine block, compare fn at +0x210.
static int compareCalls = 0;
static char compareArg0[32];
static char compareArg1[32];
static int32 FakeCompare(const char* a, const char* b) {
    ++compareCalls;
    std::strncpy(compareArg0, a, sizeof(compareArg0) - 1);
    std::strncpy(compareArg1, b, sizeof(compareArg1) - 1);
    return std::strcmp(a, b);
}
alignas(8) static char fakeEngine[0x218];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool EventIs(int32 i, const char* kind) {
    return i < eventCount && std::strcmp(events[i].kind, kind) == 0;
}

int main() {
    // Layout: two uint32[32] globals (also VALIDATE_SIZE).
    CHECK(sizeof(triggerDisplay) == 128);
    CHECK(sizeof(trapDisplay) == 128);

    // test(): compare(buffer, literal) via +0x210, result
    // discarded, nothing else touched.
    *reinterpret_cast<void**>(fakeEngine + 0x210) =
        reinterpret_cast<void*>(&FakeCompare);
    stub_RwEngineInstance = fakeEngine;
    test();
    CHECK(compareCalls == 1);
    CHECK(std::strcmp(compareArg0, "This is a test") == 0);
    CHECK(std::strcmp(compareArg1, "This is a test") == 0);
    CHECK(eventCount == 0);

    // Notify*: bare ret — counters untouched (quirk).
    SecuromDisplayInit();
    for (int32 i = 0; i < 32; ++i) {
        CHECK(triggerDisplay[i] == 1000);
        CHECK(trapDisplay[i] == 1000);
    }
    NotifyTrapFire(0);
    NotifyTrapFire(31);
    NotifyTriggerFail(7);
    NotifyTriggerFail(0xFFFFFFFFu);
    for (int32 i = 0; i < 32; ++i) {
        CHECK(triggerDisplay[i] == 1000);
        CHECK(trapDisplay[i] == 1000);
    }
    CHECK(eventCount == 0);

    // SecuromStateDisplay with sparse counters: setup order,
    // row order/positions, decrement only printed counters.
    for (int32 i = 0; i < 32; ++i) {
        triggerDisplay[i] = 0;
        trapDisplay[i] = 0;
    }
    triggerDisplay[0] = 2;
    triggerDisplay[17] = 1; // row 1, right column
    trapDisplay[16] = 3;    // row 0, right column
    trapDisplay[31] = 1;    // row 15, right column
    eventCount = 0;
    SecuromStateDisplay();
    CHECK(eventCount == 9 + 4);
    CHECK(EventIs(0, "SetColor") && events[0].a == 200 &&
          events[0].b == 200 && events[0].c == 200 &&
          events[0].d == 255);
    CHECK(EventIs(1, "SetFontStyle") && events[1].a == 1);
    CHECK(EventIs(2, "SetScale") && events[2].x == 0.8f);
    CHECK(EventIs(3, "SetEdge") && events[3].a == 2);
    CHECK(EventIs(4, "SetDropColor") && events[4].a == 0 &&
          events[4].b == 0 && events[4].c == 0 &&
          events[4].d == 255);
    CHECK(EventIs(5, "SetProportional") && events[5].a == 1);
    CHECK(EventIs(6, "SetWrapx") && events[6].x == 640.0f);
    CHECK(EventIs(7, "SetRightJustifyWrap") && events[7].x == 0.0f);
    CHECK(EventIs(8, "SetOrientation") && events[8].a == 1);
    CHECK(EventIs(9, "PrintString") && events[9].x == 30.0f &&
          events[9].y == 140.0f &&
          std::strcmp(events[9].text, "Trigger: 0") == 0);
    CHECK(EventIs(10, "PrintString") && events[10].x == 160.0f &&
          events[10].y == 152.0f &&
          std::strcmp(events[10].text, "Trigger: 17") == 0);
    CHECK(EventIs(11, "PrintString") && events[11].x == 450.0f &&
          events[11].y == 140.0f &&
          std::strcmp(events[11].text, "Trap: 16") == 0);
    CHECK(EventIs(12, "PrintString") && events[12].x == 450.0f &&
          events[12].y == 320.0f &&
          std::strcmp(events[12].text, "Trap: 31") == 0);
    CHECK(triggerDisplay[0] == 1);
    CHECK(triggerDisplay[17] == 0);
    CHECK(trapDisplay[16] == 2);
    CHECK(trapDisplay[31] == 0);

    // Second call: expired rows vanish, survivors decrement.
    eventCount = 0;
    SecuromStateDisplay();
    CHECK(eventCount == 9 + 2);
    CHECK(EventIs(9, "PrintString") &&
          std::strcmp(events[9].text, "Trigger: 0") == 0);
    CHECK(EventIs(10, "PrintString") &&
          std::strcmp(events[10].text, "Trap: 16") == 0);
    CHECK(triggerDisplay[0] == 0);
    CHECK(trapDisplay[16] == 1);

    // All-zero counters: setup still runs, no prints.
    for (int32 i = 0; i < 32; ++i) {
        triggerDisplay[i] = 0;
        trapDisplay[i] = 0;
    }
    eventCount = 0;
    SecuromStateDisplay();
    CHECK(eventCount == 9);

    // Full Init state: 64 prints, trigger pass before trap
    // pass, y = 140..320 step 12, x 30/160 then 350/450, and
    // every counter drops to 999.
    SecuromDisplayInit();
    eventCount = 0;
    SecuromStateDisplay();
    CHECK(eventCount == 9 + 64);
    for (int32 i = 0; i < 16; ++i) {
        const Event& tl = events[9 + 2 * i];
        const Event& tr = events[9 + 2 * i + 1];
        const Event& pl = events[9 + 32 + 2 * i];
        const Event& pr = events[9 + 32 + 2 * i + 1];
        char want[32];
        std::sprintf(want, "Trigger: %d", i);
        CHECK(tl.x == 30.0f && tl.y == 140.0f + 12.0f * i &&
              std::strcmp(tl.text, want) == 0);
        std::sprintf(want, "Trigger: %d", i + 16);
        CHECK(tr.x == 160.0f && tr.y == 140.0f + 12.0f * i &&
              std::strcmp(tr.text, want) == 0);
        std::sprintf(want, "Trap: %d", i);
        CHECK(pl.x == 350.0f && pl.y == 140.0f + 12.0f * i &&
              std::strcmp(pl.text, want) == 0);
        std::sprintf(want, "Trap: %d", i + 16);
        CHECK(pr.x == 450.0f && pr.y == 140.0f + 12.0f * i &&
              std::strcmp(pr.text, want) == 0);
    }
    for (int32 i = 0; i < 32; ++i) {
        CHECK(triggerDisplay[i] == 999);
        CHECK(trapDisplay[i] == 999);
    }

    if (failures == 0) {
        std::printf("test_prot_check: all checks passed\n");
        return 0;
    }
    std::printf("test_prot_check: %d failure(s)\n", failures);
    return 1;
}
