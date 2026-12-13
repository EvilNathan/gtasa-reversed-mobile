// Host tests for CFont (reversed, not device-verified). External
// symbols are stubbed here only; symbols already reversed in the
// repo (CFileMgr, CFileLoader::LoadLine, CMenuManager::DrawWindow,
// CTouchInterface::DrawHelpIcon) are weak.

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

// ---- stub state -----------------------------------------------------
static std::vector<std::string> calls;
static void Log(const char* s) { calls.emplace_back(s); }
static int Count(const char* s) {
    int n = 0;
    for (auto& c : calls)
        if (c == s)
            n++;
    return n;
}

// CRGBA ctor/dtor (external in the original, unmapped in ledger).
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}

// CSprite2d stubs.
void CSprite2d::Delete() {
    Log("SpriteDelete");
    m_pTexture = nullptr;
}
void CSprite2d::SetTexture(char* name) {
    Log((std::string("SetTexture1:") + name).c_str());
    m_pTexture = reinterpret_cast<void*>(1);
}
void CSprite2d::SetTexture(char* name, char* mask) {
    Log((std::string("SetTexture2:") + name + "," + mask).c_str());
    m_pTexture = reinterpret_cast<void*>(1);
}
void CSprite2d::SetRenderState() { Log("SpriteRenderState"); }
void CSprite2d::DrawRect(CRect const& rect, CRGBA const& colour) {
    char buf[128];
    std::snprintf(buf, sizeof buf, "DrawRect:%g,%g,%g,%g,%u",
                  rect.left, rect.top, rect.right, rect.bottom,
                  colour.r);
    Log(buf);
}
void CSprite2d::RenderVertexBuffer() { Log("RenderVertexBuffer"); }
static CRect lastRect;
static CRGBA lastColour;
static float lastUv[8];
static int addToBufferCalls;
void CSprite2d::AddToBuffer(CRect const& rect, CRGBA const& colour,
                            float u1, float v1, float u2, float v2,
                            float u3, float v3, float u4, float v4) {
    lastRect = rect;
    lastColour = colour;
    lastUv[0] = u1; lastUv[1] = v1; lastUv[2] = u2; lastUv[3] = v2;
    lastUv[4] = u3; lastUv[5] = v3; lastUv[6] = u4; lastUv[7] = v4;
    addToBufferCalls++;
    Log("AddToBuffer");
}

class CTxdStore {
public:
    static int32 AddTxdSlot(char const*, char const*, bool);
    static void LoadTxd(int32, char const*);
    static void AddRef(int32);
    static void PushCurrentTxd();
    static void SetCurrentTxd(int32, char const*);
    static void PopCurrentTxd();
    static int32 FindTxdSlot(char const*);
    static void RemoveTxdSlot(int32);
};
int32 CTxdStore::AddTxdSlot(char const* name, char const*, bool) {
    Log((std::string("AddTxdSlot:") + name).c_str());
    return 7;
}
void CTxdStore::LoadTxd(int32, char const* name) {
    Log((std::string("LoadTxd:") + name).c_str());
}
void CTxdStore::AddRef(int32) { Log("AddRef"); }
void CTxdStore::PushCurrentTxd() { Log("PushTxd"); }
void CTxdStore::SetCurrentTxd(int32, char const*) { Log("SetTxd"); }
void CTxdStore::PopCurrentTxd() { Log("PopTxd"); }
int32 CTxdStore::FindTxdSlot(char const* name) {
    Log((std::string("FindTxdSlot:") + name).c_str());
    return 9;
}
void CTxdStore::RemoveTxdSlot(int32 slot) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "RemoveTxdSlot:%d", slot);
    Log(buf);
}

class CSprite {
public:
    static void InitSpriteBuffer();
    static void FlushSpriteBuffer();
};
void CSprite::InitSpriteBuffer() { Log("InitSpriteBuffer"); }
void CSprite::FlushSpriteBuffer() { Log("FlushSpriteBuffer"); }

class CMessages {
public:
    static int32 GetGxtStringLength(GxtChar* str);
};
int32 CMessages::GetGxtStringLength(GxtChar* str) {
    int32 n = 0;
    while (str[n])
        n++;
    return n;
}

class CHudColours {
public:
    CRGBA GetRGB(uint8 index, uint8 alpha);
};
CRGBA CHudColours::GetRGB(uint8 index, uint8 alpha) {
    return CRGBA(static_cast<uint8>(index * 10),
                 static_cast<uint8>(index * 10 + 1),
                 static_cast<uint8>(index * 10 + 2), alpha);
}
CHudColours HudColour;

float GetJapaneseWidth(GxtChar ch, bool japanese) {
    Log(japanese ? "JapaneseWidth:J" : "JapaneseWidth:X");
    return ch == 0x41 ? 12.0f : 10.0f;
}
void ReadMetFile(char* name, int32 size) {
    char buf[128];
    std::snprintf(buf, sizeof buf, "ReadMetFile:%s:%d", name, size);
    Log(buf);
}
static char asciiBuf[64];
char* GxtCharToAscii(GxtChar* str, uint8) {
    int i = 0;
    while (str[i] && i < 63) {
        asciiBuf[i] = static_cast<char>(str[i]);
        i++;
    }
    asciiBuf[i] = 0;
    Log((std::string("GxtCharToAscii:") + asciiBuf).c_str());
    return asciiBuf;
}
int32 RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwRenderStateSet(int32 state, void*) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "RwRenderStateSet:%d", state);
    Log(buf);
    return 0;
}

// Already-reversed symbols: weak stubs.
__attribute__((weak)) void
MenuManagerDrawWindow(void*, CRect const& rect, char*, uint8, CRGBA,
                      uint8, uint8) asm(
    "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh");
__attribute__((weak)) void MenuManagerDrawWindow(void*,
                                                 CRect const& rect,
                                                 char*, uint8, CRGBA,
                                                 uint8, uint8) {
    char buf[128];
    std::snprintf(buf, sizeof buf, "DrawWindow:%g,%g,%g,%g",
                  rect.left, rect.top, rect.right, rect.bottom);
    Log(buf);
}
__attribute__((weak)) void
TouchInterfaceDrawHelpIcon(char const* name, float x, float y,
                           float size, int32 alpha) asm(
    "_ZN15CTouchInterface12DrawHelpIconEPKcfffi");
__attribute__((weak)) void TouchInterfaceDrawHelpIcon(char const* name,
                                                      float x, float y,
                                                      float size,
                                                      int32 alpha) {
    char buf[160];
    std::snprintf(buf, sizeof buf, "DrawHelpIcon:%s:%g,%g,%g,%d",
                  name, x, y, size, alpha);
    Log(buf);
}

// File IO (reversed): weak stubs feeding scripted lines.
static std::vector<std::string> fileLines;
static size_t filePos;
class CFileMgr {
public:
    static void SetDir(char const* dir);
    static unsigned long long OpenFile(char const* name,
                                       char const* mode);
    static int32 CloseFile(unsigned long long file);
};
__attribute__((weak)) void CFileMgr::SetDir(char const* dir) {
    Log((std::string("SetDir:") + dir).c_str());
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(char const* name, char const*) {
    Log((std::string("OpenFile:") + name).c_str());
    filePos = 0;
    return 42;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(unsigned long long) {
    Log("CloseFile");
    return 0;
}
class CFileLoader {
public:
    static char* LoadLine(unsigned long long file);
};
__attribute__((weak)) char* CFileLoader::LoadLine(unsigned long long) {
    if (filePos >= fileLines.size())
        return nullptr;
    return const_cast<char*>(fileLines[filePos++].c_str());
}

// Globals Font.cpp expects.
uint8 FrontEndMenuManagerRaw[0x100] asm("FrontEndMenuManager");
struct RsGlobalType {
    void* appName;
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalType RsGlobal;
uint8 IsJapanese;
int32 numOfPunctIndexes;
int16 JPNIndexPunct[16];
int32 jCount;
uint8 JMet[0x30 * 64];
float GLOBAL_FONT_SCALE = 1.0f;
uint8 IsInitialized;
uint16 foreign_table[128];
char gString[256];
uint8 IntroTextLinesRaw[0x44 * 96] asm(
    "_ZN11CTheScripts14IntroTextLinesE");
uint16 NumberOfIntroTextLinesThisFrameRaw asm(
    "_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");

// ---- helpers ---------------------------------------------------------
static void Reset() {
    calls.clear();
    addToBufferCalls = 0;
    std::memset(static_cast<void*>(&CFont::Details), 0, sizeof CFont::Details);
    std::memset(static_cast<void*>(&CFont::RenderState), 0, sizeof CFont::RenderState);
    std::memset(CFont::Size, 0, sizeof CFont::Size);
    for (auto& s : CFont::Sprite)
        s.m_pTexture = nullptr;
    for (auto& s : CFont::PS2Sprite)
        s.m_pTexture = nullptr;
    CFont::NewLine = 0;
    CFont::PS2Symbol = 0;
    CFont::ClearSpecialLanguages();
    IsInitialized = 0;
    IsJapanese = 0;
    numOfPunctIndexes = 0;
    jCount = 0;
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 448;
    CFont::Details.ScaleX = 1.0f;
    CFont::Details.ScaleY = 1.0f;
    CFont::Details.AlphaFade = 255.0f;
    CFont::Details.Proportional = 1;
    CFont::Details.WrapEnd = 640.0f;
    CFont::Details.Centrex = 640.0f;
    for (int i = 0; i < 209; i++) {
        CFont::Size[0].x[i] = 10;
        CFont::Size[1].x[i] = 10;
    }
    CFont::Size[0].NonProportionalWidth = 20;
    CFont::Size[1].NonProportionalWidth = 20;
    CFont::InitPerFrame();
    calls.clear();
}

static void ToGxt(GxtChar* dst, const char* src) {
    while (*src)
        *dst++ = static_cast<uint8>(*src++);
    *dst = 0;
}

int main() {
    GxtChar buf[512];

    // --- setters ---
    Reset();
    CFont::SetScale(2.0f);
    CHECK_F(CFont::Details.ScaleX, 1.08f);
    CHECK_F(CFont::Details.ScaleY, 2.0f);
    CFont::SetOrientation(0);
    CHECK(CFont::Details.Centre == 1 && CFont::Details.RightJustify == 0);
    CFont::SetOrientation(2);
    CHECK(CFont::Details.Centre == 0 && CFont::Details.RightJustify == 1);
    CFont::SetOrientation(7); // out of range: unchanged (quirk)
    CHECK(CFont::Details.RightJustify == 1);
    CFont::SetOrientation(1);
    CHECK(CFont::Details.Centre == 0 && CFont::Details.RightJustify == 0);

    CFont::SetAlphaFade(128.0f);
    CFont::SetColor(CRGBA(10, 20, 30, 200));
    CHECK(CFont::Details.Color.r == 10);
    CHECK(CFont::Details.Color.a ==
          static_cast<uint8>(static_cast<int>(128.0f * 200 / 255.0f)));
    CFont::SetDropColor(CRGBA(1, 2, 3, 255));
    // Drop alpha fades by Details.Color.a (quirk).
    CHECK(CFont::Details.DropColor.a ==
          static_cast<uint8>(static_cast<int>(
              128.0f * CFont::Details.Color.a / 255.0f)));
    CFont::SetAlphaFade(255.0f);
    CFont::SetColor(CRGBA(10, 20, 30, 200));
    CHECK(CFont::Details.Color.a == 200);

    CFont::SetDropShadowPosition(3);
    CHECK(CFont::Details.DropAmount == 3);
    CHECK(CFont::Details.EdgeAmount == 0);
    CFont::SetEdge(5);
    CHECK(CFont::Details.DropAmount == 0);
    CHECK(CFont::Details.EdgeAmount == 5);
    CHECK(CFont::Details.EdgeSpace == 5);
    CFont::UsingJapaneseLanguage = 1;
    CFont::SetEdge(5);
    CHECK(CFont::Details.EdgeAmount == 1); // Japanese cap
    CFont::SetEdge(-2);
    CHECK(CFont::Details.EdgeAmount == -2);
    CFont::UsingJapaneseLanguage = 0;

    // SetFontStyle mapping.
    CFont::SetFontStyle(0);
    CHECK(CFont::Details.Style == 0 && CFont::Details.ExtraFont == 0);
    CFont::SetFontStyle(2);
    CHECK(CFont::Details.Style == 0 && CFont::Details.ExtraFont == 2);
    CFont::SetFontStyle(3);
    CHECK(CFont::Details.Style == 1 && CFont::Details.ExtraFont == 1);
    CFont::SetFontStyle(6);
    CHECK(CFont::Details.Style == 1 && CFont::Details.ExtraFont == 0);
    CFont::SetFontStyle(9); // passed through (quirk)
    CHECK(CFont::Details.Style == 9 && CFont::Details.ExtraFont == 0);
    CFont::UsingRussianLanguage = 1;
    CFont::SetFontStyle(0);
    CHECK(CFont::Details.Style == 2 && CFont::Details.ExtraFont == 0);
    CFont::SetFontStyle(5);
    CHECK(CFont::Details.Style == 1 && CFont::Details.ExtraFont == 1);
    CFont::UsingRussianLanguage = 0;
    CFont::SetFontStyle(0);

    // --- character mapping ---
    CHECK(CFont::RemapCharacterWithoutGraphic(0x91) == 0x40);
    CHECK(CFont::RemapCharacterWithoutGraphic(0x9C) == 0);
    CHECK(CFont::RemapCharacterWithoutGraphic(0x41) == 0x41);
    CHECK(CFont::FindSubFontCharacter(1, 1) == 0xD0);
    CHECK(CFont::FindSubFontCharacter(6, 1) == 10);
    CHECK(CFont::FindSubFontCharacter(6, 2) == 0xCE);
    CHECK(CFont::FindSubFontCharacter(6, 0) == 10);
    CHECK(CFont::FindSubFontCharacter(0x3E, 1) == 0x20);
    CHECK(CFont::FindSubFontCharacter(0x3E, 2) == 0x3E);
    CHECK(CFont::FindSubFontCharacter(0x1A, 1) == 0x9A);
    CHECK(CFont::FindSubFontCharacter(8, 1) == 0x5E);
    CHECK(CFont::FindSubFontCharacter(0x8F, 2) == 0xCD);
    CHECK(CFont::FindSubFontCharacter(0x41, 1) == 0x9B);
    CHECK(CFont::FindSubFontCharacter(0x8D, 1) == 0xCC);
    CHECK(CFont::FindSubFontCharacter(0x20, 1) == 0x20);
    foreign_table[0] = 0x1234;
    CHECK(CFont::character_code(0x41) == 0x41);
    CHECK(CFont::character_code(0x80) == 0x1234);

    // --- GetCharacterSize / heights ---
    Reset();
    CHECK_F(CFont::GetCharacterSize(0x21, false), 10.0f);
    CHECK_F(CFont::GetCharacterSize(0x3F, false), 10.0f); // '?' -> 0
    CFont::Details.Proportional = 0;
    CHECK_F(CFont::GetCharacterSize(0x21, false), 20.0f);
    CFont::Details.Proportional = 1;
    CFont::Details.EdgeAmount = 2;
    CHECK_F(CFont::GetCharacterSize(0x21, false), 12.0f);
    CFont::Details.EdgeAmount = 0;
    CHECK_F(CFont::ComputeHeight(1.0f), 18.0f);
    CFont::Details.ScaleY = 2.0f;
    CHECK_F(CFont::GetHeight(false), 36.0f);
    CFont::RenderState.ScaleY = 0.5f;
    CHECK_F(CFont::GetHeight(true), 9.0f);
    CFont::Details.ScaleY = 1.0f;

    // Japanese GetCharacterSize.
    CFont::Details.Style = 2;
    CFont::UsingJapaneseLanguage = 1;
    CFont::RenderState.ScaleX = 2.0f;
    CFont::RenderState.EdgeAmount = 1;
    CHECK_F(CFont::GetCharacterSize(0x21, true), 2.0f * 13.0f);
    CHECK_F(CFont::GetCharacterSize(0x21, false), 12.0f);
    CFont::UsingJapaneseLanguage = 0;
    CFont::Details.Style = 0;

    // --- ParseToken ---
    Reset();
    CRGBA colour(255, 255, 255, 200);
    char tokenChar = 0;
    ToGxt(buf, "~R~abc");
    GxtChar* next = CFont::ParseToken(buf, colour, 0, &tokenChar);
    CHECK(next == buf + 3);
    CHECK(colour.r == 0 && colour.g == 1 && colour.b == 2);
    CHECK(colour.a == 200);
    CHECK(tokenChar == 'R');
    ToGxt(buf, "~l~");
    CFont::ParseToken(buf, colour, 0, &tokenChar);
    CHECK(colour.r == 60);
    ToGxt(buf, "~L~"); // uppercase L: no colour (quirk)
    colour = CRGBA(9, 9, 9, 9);
    tokenChar = 0;
    CFont::ParseToken(buf, colour, 0, &tokenChar);
    CHECK(colour.r == 9 && tokenChar == 0);
    ToGxt(buf, "~X~");
    tokenChar = 0;
    CFont::ParseToken(buf, colour, 0, &tokenChar);
    CHECK(CFont::PS2Symbol == 5 && tokenChar == 0);
    ToGxt(buf, "~n~");
    CFont::ParseToken(buf, colour, 0, nullptr);
    CHECK(CFont::NewLine == 1);
    ToGxt(buf, "~h~");
    colour = CRGBA(255, 255, 255, 77);
    CFont::ParseToken(buf, colour, 0, nullptr);
    CHECK(colour.r == 220 && colour.g == 255 && colour.b == 220);
    CHECK(colour.a == 77);
    colour = CRGBA(100, 200, 10, 77);
    CFont::ParseToken(buf, colour, 0, nullptr);
    CHECK(colour.r == 150 && colour.g == 255 && colour.b == 15);
    ToGxt(buf, "~R~");
    colour = CRGBA(9, 9, 9, 9);
    tokenChar = 0;
    CFont::ParseToken(buf, colour, 1, &tokenChar); // noColour
    CHECK(colour.r == 9 && tokenChar == 'R');      // still reported
    ToGxt(buf, "~long~x");
    next = CFont::ParseToken(buf, colour, 0, nullptr);
    CHECK(next == buf + 6);

    // --- FilterOutTokensFromString ---
    ToGxt(buf, "a~R~b~long~c");
    CFont::FilterOutTokensFromString(buf);
    CHECK(buf[0] == 'a' && buf[1] == 'b' && buf[2] == 'c' &&
          buf[3] == 0);

    // --- GetNextSpace ---
    Reset();
    ToGxt(buf, "abc def");
    CHECK(CFont::GetNextSpace(buf) == buf + 3);
    ToGxt(buf, "ab~R~cd ef");
    CHECK(CFont::GetNextSpace(buf) == buf + 7);
    ToGxt(buf, "abc");
    CHECK(CFont::GetNextSpace(buf) == buf + 3);

    // --- GetStringWidth ---
    Reset();
    ToGxt(buf, "abc def");
    CHECK_F(CFont::GetStringWidth(buf, 0, 0), 30.0f);
    CHECK_F(CFont::GetStringWidth(buf, 1, 0), 70.0f);
    CHECK_F(CFont::GetStringWidth(buf, 0, 0, 0), 30.0f);
    CHECK_F(CFont::GetStringWidth(buf, 1, 9, 9), 70.0f);
    ToGxt(buf, "~R~abc");
    CHECK_F(CFont::GetStringWidth(buf, 0, 0), 30.0f);
    ToGxt(buf, "~m~ab");
    // ~m~ adds ScaleY*20 in the general path.
    CHECK_F(CFont::GetStringWidth(buf, 0, 0), 20.0f + 20.0f);
    // Intro-text measuring.
    std::memset(IntroTextLinesRaw, 0, sizeof IntroTextLinesRaw);
    NumberOfIntroTextLinesThisFrameRaw = 0;
    *reinterpret_cast<float*>(IntroTextLinesRaw) = 2.0f;
    IntroTextLinesRaw[0x1C] = 1;
    *reinterpret_cast<int32*>(IntroTextLinesRaw + 0x28) = 0;
    ToGxt(buf, "ab");
    CHECK_F(CFont::GetStringWidth(buf, 0, 1), 40.0f);

    // --- LoadFontValues ---
    Reset();
    fileLines = {"# comment", "[TOTAL_FONTS]", "2", "[FONT_ID]", "1",
                 "[REPLACEMENT_SPACE_CHAR]", "33", "[UNPROP]", "44",
                 "[PROP]"};
    for (int i = 0; i < 26; i++)
        fileLines.push_back("1 2 3 4 5 6 7 8");
    CFont::LoadFontValues();
    CHECK(Count("OpenFile:DATA\\FONTS.DAT") == 1);
    CHECK(CFont::Size[1].x[0xD0] == 33);
    CHECK(CFont::Size[1].NonProportionalWidth == 44);
    CHECK(CFont::Size[1].x[0] == 1 && CFont::Size[1].x[7] == 8);
    CHECK(CFont::Size[1].x[200] == 1 && CFont::Size[1].x[207] == 8);
    CHECK(Count("CloseFile") == 1);

    // --- language textures ---
    Reset();
    CFont::AddRussianTexture(); // not initialised
    CHECK(CFont::UsingRussianLanguage == 1); // set anyway (quirk)
    CHECK(Count("AddTxdSlot:fonts") == 0);
    Reset();
    IsInitialized = 1;
    CFont::AddRussianTexture();
    CHECK(CFont::UsingRussianLanguage == 1);
    CHECK(Count("SetTexture2:font2,font2m") == 1);
    CHECK(Count("SetTexture2:font1,font1m") == 1);
    CHECK(Count("ReadMetFile:Textures\\Fonts\\RussianFont.met:512") == 1);
    CHECK(Count("SetTexture1:Textures\\Fonts\\RussianFont.png") == 1);
    CFont::AddStandardTexture(); // already loaded: no-op
    CHECK(Count("AddTxdSlot:fonts") == 1);
    CFont::Shutdown();
    CHECK(Count("SpriteDelete") == 6); // Sprite[0,1] + PS2Sprite[1..4]
    CHECK(Count("FindTxdSlot:fonts") == 1);
    CHECK(Count("FindTxdSlot:ps2btns") == 1);
    CHECK(Count("RemoveTxdSlot:9") == 2);

    // Initialise: Korean (7) falls into EFIGS (quirk).
    Reset();
    fileLines = {};
    FrontEndMenuManagerRaw[0x48] = 7;
    CFont::Initialise();
    CHECK(CFont::UsingEFIGSLanguage == 1);
    CHECK(CFont::UsingKoreanLanguage == 0);
    CHECK(IsInitialized == 1);
    CHECK_F(CFont::Details.ScaleX, 0.54f);
    CHECK(CFont::Details.Color.a == 0);
    CHECK(Count("SetTexture2:up,upA") == 1);
    CHECK(Count("SetTexture2:right,rightA") == 1);
    CHECK(Count("LoadTxd:MODELS\\PCBTNS.TXD") == 1);

    // Initialise: Japanese (6).
    Reset();
    fileLines = {};
    FrontEndMenuManagerRaw[0x48] = 6;
    CFont::Initialise();
    CHECK(CFont::UsingJapaneseLanguage == 1);
    CHECK(Count("ReadMetFile:Textures\\Fonts\\JapaneseFont.met:1024") ==
          1);

    // --- InitPerFrame ---
    CFont::Details.EdgeAmount = 3;
    CFont::Details.DropAmount = 2;
    CFont::InitPerFrame();
    CHECK(CFont::Details.EdgeAmount == 0);
    CHECK(CFont::Details.DropAmount == 0);
    CHECK(CFont::RenderState.Style == -1);
    CHECK(Count("InitSpriteBuffer") >= 1);

    // --- layout: GetNumberLines / GetTextRect / PrintString ---
    Reset();
    CFont::Details.WrapEnd = 35.0f; // "abc" (30) fits, +" def" wraps
    ToGxt(buf, "abc def");
    CHECK(CFont::GetNumberLines(0, 0, buf) == 2);
    CFont::Details.WrapEnd = 640.0f;
    CHECK(CFont::GetNumberLines(0, 0, buf) == 1);
    CRect rect;
    CFont::GetTextRect(&rect, 100, 50, buf);
    CHECK_F(rect.left, 96.0f);
    CHECK_F(rect.right, 644.0f);
    CHECK_F(rect.top, 46.0f);
    CHECK_F(rect.bottom, 50 + 18 + 4);

    Reset();
    ToGxt(buf, "*hidden");
    CFont::PrintString(0, 100, buf);
    CHECK(addToBufferCalls == 0);
    ToGxt(buf, "ab");
    CFont::PrintString(10, 100, buf);
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 2);
    CHECK(Count("FlushSpriteBuffer") == 1);
    CHECK(Count("RenderVertexBuffer") == 1);

    // Background rect + outline via DrawWindow.
    Reset();
    CFont::SetBackground(1, 1);
    CFont::SetBackgroundColor(CRGBA(5, 6, 7, 8));
    ToGxt(buf, "ab");
    CFont::PrintString(10, 100, buf);
    CHECK(Count("DrawWindow:5,95,645,123") == 1);
    CHECK(CFont::Details.Background == 0);
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 2);

    // Drop shadow: main + one offset copy.
    Reset();
    CFont::SetDropShadowPosition(2);
    ToGxt(buf, "a");
    CFont::PrintString(10, 100, buf);
    CHECK(CFont::Details.DropAmount == 2); // restored
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 2);

    // Edge: main + eight offset copies.
    Reset();
    CFont::SetEdge(1);
    ToGxt(buf, "a");
    CFont::PrintString(10, 100, buf);
    CHECK(CFont::Details.EdgeAmount == 1);
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 9);

    // Colour token inside a string reaches RenderFontBuffer.
    Reset();
    CFont::SetColor(CRGBA(255, 255, 255, 255));
    ToGxt(buf, "~R~a");
    CFont::PrintString(10, 100, buf);
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 1);
    CHECK(lastColour.r == 0 && lastColour.g == 1);
    CHECK(CFont::Details.Color.r == 255); // restored

    // ~m~ help icon.
    Reset();
    ToGxt(buf, "~m~a");
    CFont::PrintString(10, 100, buf);
    CFont::RenderFontBuffer();
    CHECK(Count("DrawHelpIcon:~m~a:10,100,18,0") == 1);
    // The ~m~ parse sets PS2Symbol=10, so the following glyph is
    // suppressed by PrintChar (quirk, TERAMATI).
    CHECK(addToBufferCalls == 0);

    // PrintStringFromBottom with two lines.
    Reset();
    CFont::Details.WrapEnd = 35.0f;
    ToGxt(buf, "abc def");
    CFont::PrintStringFromBottom(0, 200, buf);
    CFont::RenderFontBuffer();
    CHECK(addToBufferCalls == 6);

    // --- PrintChar ---
    Reset();
    CFont::RenderState.ScaleX = 1.0f;
    CFont::RenderState.ScaleY = 1.0f;
    CFont::RenderState.Proportional = 1;
    CFont::RenderState.Style = 0;
    CFont::PrintChar(10, 100, 0x21); // 'A' index
    CHECK(addToBufferCalls == 1);
    CHECK_F(lastRect.left, 10.0f);
    CHECK_F(lastRect.top, 120.0f); // y + ScaleY*40*0.5
    CHECK_F(lastRect.right, 42.0f);
    CHECK_F(lastUv[0], 0.0625f);   // col 1
    CFont::PrintChar(10, 100, 0);  // space: nothing
    CHECK(addToBufferCalls == 1);
    CFont::PrintChar(10, 5, 0x21); // culled above top margin
    CHECK(addToBufferCalls == 1);
    CFont::PrintChar(1000, 100, 0x21); // culled right
    CHECK(addToBufferCalls == 1);
    CFont::PS2Symbol = 1;
    CFont::PrintChar(10, 100, 0x21);
    CHECK(addToBufferCalls == 1);
    CFont::PS2Symbol = 0;

    // Japanese PrintChar via JMet.
    Reset();
    std::memset(JMet, 0, sizeof JMet);
    jCount = 100;
    float* uv = reinterpret_cast<float*>(JMet + 0x21 * 0x30 + 8);
    for (int i = 0; i < 8; i++)
        uv[i] = 0.1f * (i + 1);
    CFont::UsingJapaneseLanguage = 1;
    IsJapanese = 1;
    CFont::RenderState.Style = 2;
    CFont::RenderState.ScaleX = 1.0f;
    CFont::RenderState.ScaleY = 1.0f;
    CFont::Details.Style = 2;
    CFont::PrintChar(10, 100, 0x21);
    CHECK(addToBufferCalls == 1);
    CHECK_F(lastUv[0], 0.1f);
    CHECK_F(lastUv[7], 0.8f);
    // right = x + 1.0 * (12/32) * 32 = x + 12
    CHECK_F(lastRect.right, 22.0f);

    if (failures)
        std::printf("%d FAILURES\n", failures);
    else
        std::printf("ALL OK\n");
    return failures ? 1 : 0;
}
