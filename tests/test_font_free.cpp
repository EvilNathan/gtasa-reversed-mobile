// Host tests for FontFree (reversed, not device-verified).
// Symbols already reversed elsewhere (CFont language statics in
// HUD/Font.cpp, CFileMgr trio in Core/FileMgr.cpp) are weak stubs;
// printingCredits (not reversed anywhere, weak inert stub in
// collision_stubs.cpp) is a strong definition here.

#undef NDEBUG

#include "../source/game/Renderer/FontFree.h"
#include "../source/game/Core/FileMgr.h"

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

// ---- weak stubs: reversed externals --------------------------------
__attribute__((weak)) uint8 CFont::UsingJapaneseLanguage;
__attribute__((weak)) uint8 CFont::UsingRussianLanguage;
__attribute__((weak)) uint8 CFont::UsingKoreanLanguage;

// Fake in-memory file for ReadMetFile.
static std::vector<std::string> fileLines;
static std::size_t filePos;
static std::string openedName, openedMode;
static int closeCalls;
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    openedName = name;
    openedMode = mode;
    filePos = 0;
    return 42;
}
__attribute__((weak)) bool CFileMgr::ReadLine(unsigned long long file,
                                              char* buf, int32 size) {
    if (file != 42 || filePos >= fileLines.size())
        return false;
    std::snprintf(buf, static_cast<std::size_t>(size), "%s",
                  fileLines[filePos++].c_str());
    return true;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(unsigned long long) {
    closeCalls++;
    return 0;
}

// Strong: not reversed anywhere yet.
uint8 printingCredits asm("printingCredits");

static void Reset() {
    CFont::UsingJapaneseLanguage = 0;
    CFont::UsingRussianLanguage = 0;
    CFont::UsingKoreanLanguage = 0;
    printingCredits = 0;
    jCount = 0;
    numOfPunctIndexes = 0;
    FullWidthSpaceChar = 0;
    ForiegnCharFontStart = 128;
    std::memset(JMet, 0, sizeof JMet);
    std::memset(JPNIndexPunct, 0, sizeof JPNIndexPunct);
    fileLines.clear();
    closeCalls = 0;
}

static void TestGetJIndex() {
    Reset();
    // No special language: linear search over JMet[0..jCount).
    jCount = 3;
    JMet[0].unicode = 0x3042;
    JMet[1].unicode = 0x3044;
    JMet[2].unicode = 0x3046;
    CHECK(GetJIndex(0x3044) == 1);
    CHECK(GetJIndex(0x9999) == 0x1F);
    jCount = 0;
    CHECK(GetJIndex(0x3042) == 0x1F);
    // Special language formulas.
    CFont::UsingJapaneseLanguage = 1;
    jCount = 100;
    CHECK(GetJIndex(0x80B4) == 0x80B4 + 100 - 0x80B7);
    CHECK(GetJIndex(0x80B6) == 0x80B6 + 100 - 0x80B7);
    CHECK(GetJIndex(0x80B7) == 0x00B7); // high-bit mask path
    CHECK(GetJIndex(0xFFFF) == 0x7FFF);
    CHECK(GetJIndex(0x41) == 0x41 - 0x20); // jCount+0x20 > C
    jCount = 0;
    CHECK(GetJIndex(0x41) == 0x20); // fixed fallback index
    CHECK(GetJIndex(0x1F) == 0x1F - 0x20); // negative, kept
}

static void TestContainsNonAscii() {
    Reset();
    GxtChar ascii[] = {'a', 'b', 'c', 0};
    GxtChar mixed[] = {'a', 0x3042, 0};
    GxtChar empty[] = {0};
    CHECK(!containsNonAscii(ascii, -1));
    CHECK(containsNonAscii(mixed, -1));
    CHECK(!containsNonAscii(empty, -1));
    CHECK(!containsNonAscii(mixed, 1));  // bound before 2nd char
    CHECK(containsNonAscii(mixed, 2));
    CHECK(!containsNonAscii(mixed, 0));
    CHECK(!containsNonAscii(mixed, -2)); // quirk: only -1 disables
    CFont::UsingJapaneseLanguage = 1;
    CHECK(containsNonAscii(ascii, -1));
    CFont::UsingJapaneseLanguage = 0;
    CFont::UsingRussianLanguage = 1;
    CHECK(!containsNonAscii(mixed, -1));
    CFont::UsingRussianLanguage = 0;
    CFont::UsingKoreanLanguage = 1;
    CHECK(!containsNonAscii(mixed, -1));
}

static void TestPunctuation() {
    Reset();
    const GxtChar punct[] = {'!', '$', ',', '.', '/', ':', '?', '\\'};
    for (GxtChar c : punct)
        CHECK(IsPunctuation(c));
    CHECK(!IsPunctuation('a'));
    CHECK(!IsPunctuation('L')); // 0x4C is NOT in the mask
    CHECK(!IsPunctuation(0x20));
    CHECK(!IsPunctuation(0));
    // Japanese entries: stored indexes, compared against chr-0x20.
    numOfPunctIndexes = 2;
    JPNIndexPunct[0] = 5;
    JPNIndexPunct[1] = 0x3002 - 0x20;
    CHECK(isJapanesePunctuation(5));
    CHECK(!isJapanesePunctuation(6));
    CHECK(!IsPunctuation(0x25)); // flag off: no Japanese check
    CFont::UsingJapaneseLanguage = 1;
    CHECK(IsPunctuation(0x25)); // 0x25-0x20 == 5
    CHECK(IsPunctuation(0x3002));
    CHECK(!IsPunctuation(0x3003));
    numOfPunctIndexes = 0;
    CHECK(!isJapanesePunctuation(5));
}

static void TestGetJapaneseWidth() {
    Reset();
    CFont::UsingJapaneseLanguage = 1;
    jCount = 100;
    // 'A' -> index 0x21, width from JMet.
    JMet[0x21].width = 10;
    CHECK_F(GetJapaneseWidth('A', false), 10.0f);
    CHECK_F(GetJapaneseWidth(0x20, false), 15.0f);
    FullWidthSpaceChar = 0x3000 - 0x20;
    CHECK_F(GetJapaneseWidth(0x3000, false), 15.0f);
    // Full-space punctuation: first mask set -> 20, second -> metric.
    JMet['!' - 0x20].width = 7;
    JMet['$' - 0x20].width = 8;
    CHECK_F(GetJapaneseWidth('!', true), 20.0f);
    CHECK_F(GetJapaneseWidth('!', false), 7.0f);
    CHECK_F(GetJapaneseWidth('$', true), 8.0f);
    CHECK_F(GetJapaneseWidth('\\', true), 20.0f);
    // Japanese punctuation entry -> 20 only with the flag on.
    numOfPunctIndexes = 1;
    JPNIndexPunct[0] = 0x3002 - 0x20;
    JMet[0x20].width = 12; // index fallback (jCount+0x20 <= chr)
    CHECK_F(GetJapaneseWidth(0x3002, true), 20.0f);
    CHECK_F(GetJapaneseWidth(0x3002, false), 12.0f);
    // Credits + Russian + ASCII: width * 1.5.
    CFont::UsingJapaneseLanguage = 0;
    CFont::UsingRussianLanguage = 1;
    printingCredits = 1;
    CHECK_F(GetJapaneseWidth('A', false), 15.0f);
    printingCredits = 0;
    CHECK_F(GetJapaneseWidth('A', false), 10.0f);
    printingCredits = 1;
    CFont::UsingRussianLanguage = 0;
    CFont::UsingJapaneseLanguage = 1;
    CHECK_F(GetJapaneseWidth('A', false), 10.0f);
}

static void TestReadMetFile() {
    Reset();
    CFont::UsingJapaneseLanguage = 1;
    JMet[0].Index = 777; // must stay untouched (quirk)
    fileLines = {
        "METRICS1",
        "JapaneseFont 1024",
        "5 consumed flip line", // flips doIt, itself unparsed
        "12288 0 0 100 50",     // 0x3000 full-width space
        "12290 10 20 110 70",   // 0x3002 punctuation
        "65 0 0 10 10",         // ASCII, not foreign
        "128 5 5 25 15",        // first >= 0x80
        "short",                // < 10 chars: ends the read
        "9999 0 0 1 1",         // never reached
    };
    ReadMetFile(const_cast<char*>("Textures\\Fonts\\JapaneseFont.met"),
                100);
    CHECK(openedMode == "r");
    CHECK(closeCalls == 1);
    CHECK(jCount == 4);
    CHECK(JMet[0].Index == 777);
    CHECK(JMet[0].unicode == 0x3000);
    CHECK_F(JMet[0].tu2, 1.0f);
    CHECK_F(JMet[0].tv3, 0.5f);
    CHECK(JMet[0].width == 100);
    CHECK(JMet[0].height == 50);
    CHECK(FullWidthSpaceChar == 0);
    CHECK(JMet[1].unicode == 0x3002);
    CHECK_F(JMet[1].tu1, 0.1f);
    CHECK_F(JMet[1].tv1, 0.2f);
    CHECK_F(JMet[1].tu4, 1.1f);
    CHECK_F(JMet[1].tv4, 0.7f);
    CHECK(JMet[1].width == 100);
    CHECK(JMet[1].height == 50);
    CHECK(numOfPunctIndexes == 1); // duplicate table entry: once
    CHECK(JPNIndexPunct[0] == 1);
    // 0x3000 at index 0 sets it to 0, which still passes the
    // <= 0 test, so index 1 overwrites it (quirk).
    CHECK(ForiegnCharFontStart == 1);
    // Russian header: doIt stays off until a '5' line.
    Reset();
    fileLines = {
        "METRICS1",
        "RussianFont 512",
        "1040 0 0 10 10", // not '5': still skipping
        "5 flip",
        "1040 0 0 10 10",
    };
    ReadMetFile(const_cast<char*>("Textures\\Fonts\\RussianFont.met"),
                10);
    CHECK(jCount == 1);
    CHECK(JMet[0].unicode == 1040);
    CHECK(numOfPunctIndexes == 0); // Japanese flag off
    // EOF without headers: nothing parsed, globals reset.
    Reset();
    jCount = 55;
    fileLines = {"METRICS1"};
    ReadMetFile(const_cast<char*>("x.met"), 10);
    CHECK(jCount == 0);
    CHECK(closeCalls == 1);
}

static bool GxtEq(const GxtChar* a, const char* b) {
    while (*b)
        if (*a++ != static_cast<uint8>(*b++))
            return false;
    return *a == 0;
}

static void TestStrings() {
    Reset();
    GxtChar buf[32];
    AsciiToGxtChar("Ab\x80z", buf);
    CHECK(buf[0] == 'A' && buf[1] == 'b' && buf[2] == 0x80 &&
          buf[3] == 'z' && buf[4] == 0);
    buf[0] = 0x1234;
    AsciiToGxtChar(nullptr, buf); // quirk: writes nothing
    CHECK(buf[0] == 0x1234);
    AsciiToGxtChar("", buf);
    CHECK(buf[0] == 0);

    GxtChar base[32] = {'a', 'b', 0};
    GxtChar tail[] = {'c', 'd', 0};
    CHECK(GxtCharStrcat(base, tail) == base);
    CHECK(GxtEq(base, "abcd"));
    GxtChar empty[] = {0};
    CHECK(GxtCharStrcat(base, empty) == base);
    CHECK(GxtEq(base, "abcd"));

    CHECK(GxtCharStrcpy(buf, base) == buf);
    CHECK(GxtEq(buf, "abcd"));
    CHECK(GxtCharStrlen(buf) == 4);
    CHECK(GxtCharStrlen(empty) == 0);

    GxtChar ovr[32] = {'a', 'b', 'c', 'd', 'e', 0};
    GxtChar xy[] = {'x', 'y', 0};
    CHECK(GxtCharOvrStr(ovr, xy, 2) == ovr);
    CHECK(GxtEq(ovr, "abxy"));
    GxtChar ovr2[32] = {'a', 'b', 'c', 0};
    GxtCharOvrStr(ovr2, xy, 0);
    CHECK(GxtEq(ovr2, "xy"));
    GxtChar ovr3[32] = {'a', 'b', 'c', 0};
    GxtCharOvrStr(ovr3, xy, -3);
    CHECK(GxtEq(ovr3, "xy"));

    GxtChar mixed[] = {'a', 'Z', 'z', '{', 0xE0, 0};
    CHECK(GxtCharMakeUpperCase(buf, mixed) == buf);
    CHECK(buf[0] == 'A' && buf[1] == 'Z' && buf[2] == 'Z' &&
          buf[3] == '{' && buf[4] == 0xE0 && buf[5] == 0);

    char s1[] = "aZz{`";
    MakeUpperCase(s1);
    CHECK(std::strcmp(s1, "AZZ{`") == 0);
    char s2[] = "AzZ[@";
    MakeLowerCase(s2);
    CHECK(std::strcmp(s2, "azz[@") == 0);
    char s3[] = "";
    MakeUpperCase(s3);
    MakeLowerCase(s3);
    CHECK(s3[0] == 0);
}

int main() {
    TestGetJIndex();
    TestContainsNonAscii();
    TestPunctuation();
    TestGetJapaneseWidth();
    TestReadMetFile();
    TestStrings();
    if (failures == 0)
        std::printf("test_font_free: all checks passed\n");
    return failures != 0;
}
