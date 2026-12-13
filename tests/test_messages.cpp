// Host tests for CMessages (reversed, not device-verified).
// External symbols are stubbed here only; symbols already reversed
// in the repo (CTimer::m_snTimeInMilliseconds,
// CTheScripts::bDrawSubtitlesBeforeFade, CHud::m_BigMessage /
// SetMessage / SetBigMessage / GetRidOfAllHudMessages,
// BigMessageInUse) are weak so the real definitions win if linked.

#include "../source/game/HUD/Messages.h"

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

#define WEAK __attribute__((weak))

// ---- stub state -----------------------------------------------------
static uint32& Now() {
    static uint32 now = 0;
    return now;
}
static std::vector<std::string> hudCalls;
static std::string GxtToString(uint16 const* s) {
    std::string out;
    if (s)
        while (*s)
            out += static_cast<char>(*s++);
    return out;
}
static void MakeGxt(uint16* dst, char const* src) {
    while (*src)
        *dst++ = static_cast<uint8>(*src++);
    *dst = 0;
}

extern uint32 stub_Time asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint32 stub_Time;
extern uint8 stub_DrawSubtitles
    asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
WEAK uint8 stub_DrawSubtitles;
extern uint16 stub_BigMessage[8][128] asm("_ZN4CHud12m_BigMessageE");
WEAK uint16 stub_BigMessage[8][128];

extern "C" {
WEAK char TheText[0x1000];
WEAK float BigMessageInUse[8];
extern uint8 SkipBriefsClear; // defined in Messages.cpp
} // extern "C"

WEAK void stub_SetMessage(uint16* message)
    asm("_ZN4CHud10SetMessageEPt");
WEAK void stub_SetMessage(uint16* message) {
    hudCalls.push_back("SetMessage:" + GxtToString(message));
}
WEAK void stub_SetBigMessage(uint16* message, uint16 style)
    asm("_ZN4CHud13SetBigMessageEPtt");
WEAK void stub_SetBigMessage(uint16* message, uint16 style) {
    hudCalls.push_back("SetBigMessage" + std::to_string(style) + ":" +
                       GxtToString(message));
}
WEAK void stub_GetRidOfAllHudMessages(uint8 flag)
    asm("_ZN4CHud22GetRidOfAllHudMessagesEh");
WEAK void stub_GetRidOfAllHudMessages(uint8 flag) {
    hudCalls.push_back("GetRidOfAll:" + std::to_string(flag));
}

// CText::Get / AsciiToGxtChar: not reversed in the ledger yet.
static uint16 textGetResult[64];
static std::string lastTextKey;
uint16* stub_TextGet(void*, char const* key) asm("_ZN5CText3GetEPKc");
uint16* stub_TextGet(void*, char const* key) {
    lastTextKey = key;
    MakeGxt(textGetResult, (std::string("TXT:") + key).c_str());
    return textGetResult;
}
void stub_AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
void stub_AsciiToGxtChar(char const* ascii, uint16* gxt) {
    MakeGxt(gxt, ascii);
}

static void Reset() {
    std::memset(CMessages::BIGMessages, 0,
                sizeof(CMessages::BIGMessages));
    std::memset(CMessages::BriefMessages, 0,
                sizeof(CMessages::BriefMessages));
    std::memset(CMessages::PreviousBriefs, 0,
                sizeof(CMessages::PreviousBriefs));
    SkipBriefsClear = 0;
    stub_Time = Now() = 1000;
    stub_DrawSubtitles = 0;
    hudCalls.clear();
}

int main() {
    uint16 a[64], b[64], c[64], d[64], buf[400];
    MakeGxt(a, "HELLO");
    MakeGxt(b, "WORLD");
    MakeGxt(c, "HELLO WORLD");
    MakeGxt(d, "X");

    // GXT helpers.
    CHECK(CMessages::GetGxtStringLength(a) == 5);
    MakeGxt(buf, "");
    CHECK(CMessages::GetGxtStringLength(buf) == 0);
    CMessages::GxtStringCopy(buf, c, 6);
    CHECK(GxtToString(buf) == "HELLO");
    CMessages::GxtStringCopy(buf, nullptr, 4);
    CHECK(buf[0] == 0 && buf[3] == 0);
    CMessages::GxtStringCopy(buf, c, 0);
    CHECK(buf[0] == 0);
    CHECK(CMessages::GxtStringCompare(a, a, 5) == 1);
    CHECK(CMessages::GxtStringCompare(a, b, 5) == 0);
    CHECK(CMessages::GxtStringCompare(a, c, 5) == 1); // both >= len
    CHECK(CMessages::GxtStringCompare(a, c, 6) == 0);
    CHECK(CMessages::GxtStringCompare(a, b, 0) == 1);

    // InsertNumberInString: ~1~ tokens, 7th reuses 6th number.
    MakeGxt(a, "A~1~B~1~C");
    CMessages::InsertNumberInString(a, 42, -7, 0, 0, 0, 0, buf);
    CHECK(GxtToString(buf) == "A42B-7C");
    MakeGxt(a, "~1~~1~~1~~1~~1~~1~~1~");
    CMessages::InsertNumberInString(a, 1, 2, 3, 4, 5, 6, buf);
    CHECK(GxtToString(buf) == "1234566");
    CMessages::InsertNumberInString(nullptr, 1, 2, 3, 4, 5, 6, buf);
    CHECK(buf[0] == 0);
    MakeGxt(a, "plain");
    CMessages::InsertNumberInString(a, 1, 2, 3, 4, 5, 6, buf);
    CHECK(GxtToString(buf) == "plain");

    // InsertStringInString: ~a~ replacement, null/-1 insert, memset.
    MakeGxt(buf, "say ~a~!");
    MakeGxt(b, "hi");
    CMessages::InsertStringInString(buf, b);
    CHECK(GxtToString(buf) == "say hi!");
    CHECK(buf[399] == 0);
    MakeGxt(buf, "keep");
    CMessages::InsertStringInString(buf, nullptr);
    CHECK(GxtToString(buf) == "keep");
    CMessages::InsertStringInString(
        buf, reinterpret_cast<uint16*>(-1));
    CHECK(GxtToString(buf) == "keep");
    CMessages::InsertStringInString(nullptr, b); // no crash

    // CutString.
    {
        char str[] = "one two three four";
        char* out[8] = {};
        int16 n = CMessages::CutString(7, str, out);
        CHECK(n == 3);
        CHECK(std::string(out[0]) == "one two");
        CHECK(std::string(out[1]) == "three");
        CHECK(std::string(out[2]) == "four");
        char empty[] = "";
        CHECK(CMessages::CutString(7, empty, out) == 0);
    }

    // Init / ClearPreviousBriefArray / SkipBriefsClear.
    Reset();
    MakeGxt(a, "MSG1");
    CMessages::AddMessage("LBL1", a, 5000, 1, true);
    CHECK(CMessages::BriefMessages[0].pMessage == a);
    CHECK(CMessages::BriefMessages[0].WhenStarted == 1000);
    CHECK(CMessages::PreviousBriefs[0].pMessage == a);
    CHECK(std::string(CMessages::PreviousBriefs[0].TextLabel) ==
          "LBL1");
    CMessages::Init();
    CHECK(CMessages::BriefMessages[0].pMessage == nullptr);
    CHECK(CMessages::PreviousBriefs[0].pMessage == nullptr);
    CHECK(CMessages::PreviousBriefs[0].TextLabel[0] == 0);
    std::strcpy(CMessages::PreviousBriefs[0].TextLabel, "KEEP");
    SkipBriefsClear = 1;
    CMessages::ClearPreviousBriefArray();
    CHECK(std::string(CMessages::PreviousBriefs[0].TextLabel) ==
          "KEEP");

    // AddMessage queue + full queue drops; JumpQ overwrites front.
    Reset();
    uint16 msgs[9][8];
    for (int i = 0; i < 9; i++)
        MakeGxt(msgs[i], (std::string("M") + std::to_string(i)).c_str());
    for (int i = 0; i < 9; i++)
        CMessages::AddMessage(nullptr, msgs[i], 100, 0, false);
    CHECK(CMessages::BriefMessages[7].pMessage == msgs[7]);
    CMessages::AddMessageJumpQ("JUMP", msgs[8], 100, 2, false);
    CHECK(CMessages::BriefMessages[0].pMessage == msgs[8]);
    CHECK(CMessages::BriefMessages[1].pMessage == msgs[1]);

    // Process: brief expiry shifts queue, adds front to previous.
    Reset();
    CMessages::AddMessage("ONE", msgs[0], 100, 0, false);
    CMessages::AddMessage("TWO", msgs[1], 100, 0, true);
    stub_Time = 1100; // not yet (needs > start+duration)
    CMessages::Process();
    CHECK(CMessages::BriefMessages[0].pMessage == msgs[0]);
    stub_Time = 1101;
    CMessages::Process();
    CHECK(CMessages::BriefMessages[0].pMessage == msgs[1]);
    CHECK(CMessages::BriefMessages[0].WhenStarted == 1101);
    CHECK(CMessages::BriefMessages[1].pMessage == nullptr);
    CHECK(CMessages::PreviousBriefs[0].pMessage == msgs[1]);

    // Big messages: AddBigMessageQ queue, Process expiry, Display.
    Reset();
    MakeGxt(a, "BIG ~1~");
    MakeGxt(b, "NEXT");
    CMessages::AddBigMessageQ(a, 100, 2);
    CMessages::AddBigMessageQ(b, 100, 2);
    CHECK(CMessages::BIGMessages[2][1].pMessage == b);
    CMessages::Display(1);
    CHECK(hudCalls.size() == 8);
    CHECK(hudCalls[2] == "SetBigMessage2:BIG -1");
    stub_Time = 2000;
    CMessages::Process();
    CHECK(CMessages::BIGMessages[2][0].pMessage == b);
    CHECK(CMessages::BIGMessages[2][0].WhenStarted == 2000);

    // Display(0): brief only when bDrawSubtitlesBeforeFade == 0.
    Reset();
    MakeGxt(a, "brief ~a~");
    MakeGxt(b, "txt");
    CMessages::AddMessageWithString(a, 100, 0, b, false);
    CHECK(CMessages::BriefMessages[0].pShortMessage == b);
    CMessages::Display(0);
    CHECK(hudCalls.size() == 1);
    CHECK(hudCalls[0] == "SetMessage:brief txt");
    stub_DrawSubtitles = 1;
    hudCalls.clear();
    CMessages::Display(0);
    CHECK(hudCalls.empty());

    // WithNumber variants store numbers, keep original pointer.
    Reset();
    MakeGxt(a, "n=~1~");
    CMessages::AddMessageWithNumber("NUM", a, 100, 3, 9, 8, 7, 6, 5,
                                    4, true);
    CHECK(CMessages::BriefMessages[0].pMessage == a);
    CHECK(CMessages::BriefMessages[0].NumberToInsert == 9);
    CHECK(CMessages::BriefMessages[0].NumberToInsert6 == 4);
    CHECK(CMessages::PreviousBriefs[0].NumberToInsert == 9);
    CMessages::AddBigMessageWithNumberQ(a, 100, 1, 1, 2, 3, 4, 5, 6);
    CHECK(CMessages::BIGMessages[1][0].NumberToInsert6 == 6);
    CMessages::AddMessageJumpQWithNumber(b, 100, 0, 1, 1, 1, 1, 1, 1,
                                         false);
    CHECK(CMessages::BriefMessages[0].pMessage == b);
    CMessages::AddBigMessageWithNumber(b, 100, 1, 2, 2, 2, 2, 2, 2);
    CHECK(CMessages::BIGMessages[1][0].pMessage == b);
    CMessages::AddMessageJumpQWithString(a, 100, 0, b, false);
    CHECK(CMessages::BriefMessages[0].pShortMessage == b);

    // AddToPreviousBriefArray dedupe + newest-first + full quirk.
    Reset();
    MakeGxt(a, "P1");
    MakeGxt(b, "P2");
    CMessages::AddToPreviousBriefArray("A", a, 1, 2, 3, 4, 5, 6,
                                       nullptr);
    CMessages::AddToPreviousBriefArray("B", a, 1, 2, 3, 4, 5, 6,
                                       nullptr); // duplicate, label ignored
    CHECK(CMessages::PreviousBriefs[1].pMessage == nullptr);
    CMessages::AddToPreviousBriefArray("B", b, 1, 2, 3, 4, 5, 6,
                                       nullptr);
    CHECK(CMessages::PreviousBriefs[0].pMessage == b);
    CHECK(CMessages::PreviousBriefs[1].pMessage == a);
    // ReloadPreviousBriefArray re-resolves labels, clears short.
    CMessages::PreviousBriefs[0].pShortMessage = b;
    CMessages::ReloadPreviousBriefArray();
    CHECK(lastTextKey == "A"); // last labelled entry scanned
    CHECK(CMessages::PreviousBriefs[0].pMessage == textGetResult);
    CHECK(CMessages::PreviousBriefs[0].pShortMessage == nullptr);

    // ClearMessages flag preserves big styles 1 and 4.
    Reset();
    for (int s = 0; s < 8; s++)
        CMessages::AddBigMessage(a, 100, static_cast<uint16>(s));
    CMessages::AddMessage(nullptr, a, 100, 0, false);
    CMessages::ClearMessages(1);
    CHECK(CMessages::BIGMessages[0][0].pMessage == nullptr);
    CHECK(CMessages::BIGMessages[1][0].pMessage == a);
    CHECK(CMessages::BIGMessages[3][0].pMessage == nullptr);
    CHECK(CMessages::BIGMessages[4][0].pMessage == a);
    CHECK(CMessages::BriefMessages[0].pMessage == nullptr);
    CMessages::AddMessage(nullptr, a, 100, 0, false);
    CMessages::ClearSmallMessagesOnly();
    CHECK(CMessages::BriefMessages[0].pMessage == nullptr);
    CHECK(CMessages::BIGMessages[1][0].pMessage == a);

    // ClearThisPrint: exact match removal + shift; stops at empty.
    Reset();
    MakeGxt(a, "AAA");
    MakeGxt(b, "BBB");
    MakeGxt(c, "CCC");
    CMessages::AddMessage(nullptr, a, 100, 0, false);
    CMessages::AddMessage(nullptr, b, 100, 0, false);
    CMessages::AddMessage(nullptr, c, 100, 0, false);
    MakeGxt(d, "BBB");
    CMessages::ClearThisPrint(d);
    CHECK(CMessages::BriefMessages[0].pMessage == a);
    CHECK(CMessages::BriefMessages[1].pMessage == c);
    CHECK(CMessages::BriefMessages[2].pMessage == nullptr);
    MakeGxt(d, "ZZZ");
    CMessages::ClearThisPrint(d); // no match, no prefix: returns
    CHECK(CMessages::BriefMessages[0].pMessage == a);

    // ClearThisBigPrint / Now.
    Reset();
    CMessages::AddBigMessageQ(a, 100, 5);
    CMessages::AddBigMessageQ(b, 100, 5);
    stub_BigMessage[5][0] = 'Q';
    BigMessageInUse[5] = 3.0f;
    CMessages::ClearThisBigPrintNow(5);
    CHECK(CMessages::BIGMessages[5][0].pMessage == b);
    CHECK(stub_BigMessage[5][0] == 0);
    CHECK(BigMessageInUse[5] == 0.0f);
    MakeGxt(d, "BBB");
    CMessages::ClearThisBigPrint(d);
    CHECK(CMessages::BIGMessages[5][0].pMessage == nullptr);

    // ClearAllMessagesDisplayedByGame.
    Reset();
    CMessages::AddMessage("LBL", a, 100, 0, true);
    CMessages::ClearAllMessagesDisplayedByGame(0);
    CHECK(CMessages::BriefMessages[0].pMessage == nullptr);
    CHECK(CMessages::PreviousBriefs[0].pMessage == nullptr);
    CHECK(hudCalls.size() == 1 && hudCalls[0] == "GetRidOfAll:0");

    if (failures == 0)
        std::printf("test_messages: all checks passed\n");
    return failures ? 1 : 0;
}
