// Host tests for CHIDKeyboard (reversed, not device-verified).
// Symbols already reversed elsewhere (CHID, CSprite2d, CFont,
// CFileMgr, ...) are stubbed weak here so the real objects win
// at integration; the LIB_/OS_ input layer is stubbed too.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/HUD/HIDKeyboard.h"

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
#define CHECK_STR(a, b) CHECK(std::strcmp((a), (b)) == 0)

// ---- stub state ----------------------------------------------------
static int32 g_keyState[128];
static int32 g_pointerButton[8];
static float g_wheel;
static double g_time;
static HIDInputType g_inputType = HID_INPUT_TYPE_KEYBOARD;
static char g_lastTextTag[64];
static GxtChar g_textBuf[64];
static int g_spriteCtorCalls, g_spriteDtorCalls;
static char g_textureName[64];
static int g_loadDbCalls, g_unloadDbCalls;
static int g_drawCalls;
static CRect g_drawRect;
static float g_drawUV[8];
static uint8 g_drawAlpha;
static std::string g_written;
static std::vector<std::string> g_lines;
static size_t g_lineIndex;
static char g_lineBuf[512];
static bool g_fileExists = true;
static char g_lastDir[64];
static std::vector<std::string> g_fontCalls;
static float g_printX, g_printY, g_centreSize, g_lastScale;
static float g_stringWidth = 10.0f;
static float g_fontHeight = 20.0f;

// ---- weak stubs for already-reversed symbols -----------------------
#pragma weak _ZN4CHIDC2Ev
#pragma weak _ZN4CHIDD2Ev
#pragma weak _ZN4CHIDD1Ev
#pragma weak _ZN4CHIDD0Ev
#pragma weak _ZN4CHID25InternalCacheAnalogValuesEj
#pragma weak _ZN4CHID20InternalDrawHelpIconEPKc10HIDMappingfffib
#pragma weak _ZN4CHID21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_
#pragma weak _ZN4CHID24InternalIsReleasedPositiveE10HIDMapping
#pragma weak _ZN4CHID24InternalIsReleasedNegativeE10HIDMapping
#pragma weak _ZN4CHID23InternalIsPressedPositiveE10HIDMapping
#pragma weak _ZN4CHID23InternalIsPressedNegativeE10HIDMapping
#pragma weak _ZN4CHID21InternalMappingIsAnalogE10HIDMapping
#pragma weak _ZN4CHID24InternalGetMappingWeightE10HIDMapping
#pragma weak _ZN4CHID23InternalFlushQueuedTextEv
#pragma weak _ZN4CHID24InternalRemoveQueuedTextEv
#pragma weak _ZN4CHID14InternalUpdateEv
#pragma weak _ZN4CHID16GetMappingByNameEPKc
#pragma weak _ZN4CHID12GetInputTypeEv
#pragma weak _ZN5CRGBAC1Ehhhh
#pragma weak _ZN5CRGBAC2Ehhhh
#pragma weak _ZN5CRGBAD1Ev
#pragma weak _ZN5CRGBAD2Ev
#pragma weak _ZN5CFont13SetBackgroundEhh
#pragma weak _ZN5CFont14SetOrientationEh
#pragma weak _ZN5CFont13SetCentreSizeEf
#pragma weak _ZN5CFont15SetProportionalEh
#pragma weak _ZN5CFont7SetEdgeEa
#pragma weak _ZN5CFont12SetFontStyleEh
#pragma weak _ZN5CFont8SetColorE5CRGBA
#pragma weak _ZN5CFont12SetDropColorE5CRGBA
#pragma weak _ZN5CFont8SetScaleEf
#pragma weak _ZN5CFont14GetStringWidthEPthh
#pragma weak _ZN5CFont9GetHeightEb
#pragma weak _ZN5CFont11PrintStringEffPt
#pragma weak _ZN5CFont16RenderFontBufferEv
#pragma weak _ZN5CText3GetEPKc
#pragma weak _ZN8CFileMgr6SetDirEPKc
#pragma weak _ZN8CFileMgr17SetDirMyDocumentsEv
#pragma weak _ZN8CFileMgr8OpenFileEPKcS1_
#pragma weak _ZN8CFileMgr18OpenFileForWritingEPKc
#pragma weak _ZN8CFileMgr9CloseFileEy
#pragma weak _ZN8CFileMgr5WriteEyPci
#pragma weak _ZN11CFileLoader8LoadLineEy
#pragma weak _ZN15CTouchInterface13LoadTextureDBEv
#pragma weak _ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime
#pragma weak _Z17LIB_KeyboardState13OSKeyboardKey
#pragma weak _Z20LIB_PointerGetButtonii
#pragma weak _Z19LIB_PointerGetWheeli
#pragma weak _Z15OS_TimeAccuratev
CHID* CHID::m_pInstance[4] __attribute__((weak));
OSArray<MappingPair> CHID::m_MappingPairs __attribute__((weak));

CHID::CHID() {}
CHID::~CHID() {}
void CHID::InternalCacheAnalogValues(uint32) {}
void CHID::InternalDrawHelpIcon(const char*, HIDMapping, float,
                                float, float, int32, bool) {}
CSprite2d* CHID::InternalGetHelpSprite(const char*, HIDMapping,
                                       CVector2D*, CVector2D*) {
    return nullptr;
}
bool CHID::InternalIsReleasedPositive(HIDMapping) {
    return false;
}
bool CHID::InternalIsReleasedNegative(HIDMapping) {
    return false;
}
bool CHID::InternalIsPressedPositive(HIDMapping) {
    return false;
}
bool CHID::InternalIsPressedNegative(HIDMapping) {
    return false;
}
bool CHID::InternalMappingIsAnalog(HIDMapping) {
    return false;
}
float CHID::InternalGetMappingWeight(HIDMapping) {
    return 1.0f;
}
void CHID::InternalFlushQueuedText() {}
void CHID::InternalRemoveQueuedText() {}
void CHID::InternalUpdate() {}

HIDMapping CHID::GetMappingByName(const char* name) {
    if (std::strcmp(name, "ATTACK") == 0)
        return HID_MAPPING_ATTACK;
    if (std::strcmp(name, "SPRINT") == 0)
        return HID_MAPPING_SPRINT;
    if (std::strcmp(name, "JUMP") == 0)
        return HID_MAPPING_JUMP;
    return HID_MAPPING_UNKNOWN;
}
HIDInputType CHID::GetInputType() {
    return g_inputType;
}

// CSprite2d (Renderer/Sprite2d.cpp, reversed)
__attribute__((weak)) void StubSpriteCtor(CSprite2d* self)
    asm("_ZN9CSprite2dC1Ev");
void StubSpriteCtor(CSprite2d* self) {
    self->m_pTexture = nullptr;
    g_spriteCtorCalls++;
}
__attribute__((weak)) void StubSpriteDtor(CSprite2d*)
    asm("_ZN9CSprite2dD1Ev");
void StubSpriteDtor(CSprite2d*) { g_spriteDtorCalls++; }
__attribute__((weak)) void StubSpriteSetTexture(CSprite2d* self,
                                                char* name)
    asm("_ZN9CSprite2d10SetTextureEPc");
void StubSpriteSetTexture(CSprite2d* self, char* name) {
    std::strncpy(g_textureName, name, sizeof(g_textureName) - 1);
    self->m_pTexture = g_textureName;
}
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8, uint8, uint8, uint8);
    ~CRGBA();
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_) 
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}
__attribute__((weak)) void StubSpriteDraw(CSprite2d*,
                                          const CRect&,
                                          const CRGBA&, float,
                                          float, float, float,
                                          float, float, float,
                                          float)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
void StubSpriteDraw(CSprite2d*, const CRect& rect,
                    const CRGBA& colour, float u1, float v1,
                    float u2, float v2, float u3, float v3,
                    float u4, float v4) {
    g_drawCalls++;
    g_drawRect = rect;
    g_drawAlpha = colour.a;
    g_drawUV[0] = u1; g_drawUV[1] = v1; g_drawUV[2] = u2;
    g_drawUV[3] = v2; g_drawUV[4] = u3; g_drawUV[5] = v3;
    g_drawUV[6] = u4; g_drawUV[7] = v4;
}

// CFont (HUD/Font.cpp, reversed)
class CFont {
public:
    static void SetBackground(uint8, uint8);
    static void SetOrientation(uint8);
    static void SetCentreSize(float);
    static void SetProportional(uint8);
    static void SetEdge(int8);
    static void SetFontStyle(uint8);
    static void SetColor(CRGBA);
    static void SetDropColor(CRGBA);
    static void SetScale(float);
    static float GetStringWidth(GxtChar*, uint8, uint8);
    static float GetHeight(bool);
    static void PrintString(float, float, GxtChar*);
    static void RenderFontBuffer();
};
void CFont::SetBackground(uint8, uint8) {
    g_fontCalls.push_back("bg");
}
void CFont::SetOrientation(uint8) {}
void CFont::SetCentreSize(float s) {
    g_centreSize = s;
}
void CFont::SetProportional(uint8) {}
void CFont::SetEdge(int8) {}
void CFont::SetFontStyle(uint8) {}
void CFont::SetColor(CRGBA) {}
void CFont::SetDropColor(CRGBA) {}
void CFont::SetScale(float s) {
    g_lastScale = s;
}
float CFont::GetStringWidth(GxtChar*, uint8, uint8) {
    return g_stringWidth;
}
float CFont::GetHeight(bool) {
    return g_fontHeight;
}
void CFont::PrintString(float x, float y, GxtChar*) {
    g_printX = x;
    g_printY = y;
    g_fontCalls.push_back("print");
}
void CFont::RenderFontBuffer() {
    g_fontCalls.push_back("render");
}

// CText / CCheat / RsGlobal (external)
class CText {
public:
    GxtChar* Get(const char* key);
};
CText TheText __attribute__((weak));
GxtChar* CText::Get(const char* key) {
    std::strncpy(g_lastTextTag, key, sizeof(g_lastTextTag) - 1);
    g_textBuf[0] = static_cast<GxtChar>(key[0]);
    g_textBuf[1] = 0;
    return g_textBuf;
}
class CCheat {
public:
    static bool m_bShowMappings;
};
bool CCheat::m_bShowMappings __attribute__((weak));
struct RsGlobalType {
    int32 pad0, pad1, maximumWidth, maximumHeight;
};
RsGlobalType RsGlobal __attribute__((weak)) = {0, 0, 1280, 720};

// CFileMgr / CFileLoader / CTouchInterface (reversed)
class CFileMgr {
public:
    static void SetDir(const char*);
    static void SetDirMyDocuments();
    static unsigned long long OpenFile(const char*, const char*);
    static unsigned long long OpenFileForWriting(const char*);
    static int32 CloseFile(unsigned long long);
    static int32 Write(unsigned long long, char*, int32);
};
void CFileMgr::SetDir(const char* dir) {
    std::strncpy(g_lastDir, dir, sizeof(g_lastDir) - 1);
}
void CFileMgr::SetDirMyDocuments() {
    std::strcpy(g_lastDir, "<docs>");
}
unsigned long long CFileMgr::OpenFile(const char*, const char*) {
    g_lineIndex = 0;
    return g_fileExists ? 1 : 0;
}
unsigned long long CFileMgr::OpenFileForWriting(const char*) {
    return 1;
}
int32 CFileMgr::CloseFile(unsigned long long) { return 0; }
int32 CFileMgr::Write(unsigned long long, char* buf, int32 size) {
    g_written.append(buf, static_cast<size_t>(size));
    return size;
}
class CFileLoader {
public:
    static char* LoadLine(unsigned long long);
};
char* CFileLoader::LoadLine(unsigned long long) {
    if (g_lineIndex >= g_lines.size())
        return nullptr;
    std::strncpy(g_lineBuf, g_lines[g_lineIndex++].c_str(),
                 sizeof(g_lineBuf) - 1);
    return g_lineBuf;
}
struct TextureDatabaseRuntime;
class CTouchInterface {
public:
    static TextureDatabaseRuntime* LoadTextureDB();
    static void UnloadTextureDB(TextureDatabaseRuntime*);
};
TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() {
    g_loadDbCalls++;
    return nullptr;
}
void CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*) {
    g_unloadDbCalls++;
}

// LIB_/OS_ input layer (external, not reversed)
int32 LIB_KeyboardState(OSKeyboardKey key) {
    return (key >= 0 && key < 128) ? g_keyState[key] : 0;
}
int32 LIB_PointerGetButton(int32, int32 button) {
    return (button >= 0 && button < 8) ? g_pointerButton[button]
                                       : 0;
}
float LIB_PointerGetWheel(int32) {
    return g_wheel;
}
double OS_TimeAccurate() { return g_time; }

// ---- test subclass -------------------------------------------------
struct TestKeyboard : CHIDKeyboard {
    CRect uv{0.0f, 0.25f, 0.5f, 0.0f};
    int doDefaultCalls = 0;
    explicit TestKeyboard(const char* name) : CHIDKeyboard(name) {}
    CRect FindUVsFromMapping(const char*, HIDMapping, bool)
        override {
        return uv;
    }
    void DoDefaultMappings() override { doDefaultCalls++; }
};

int main() {
    // MappingPairs for Save (index == mapping, as in CHID ctor).
    static MappingPair pairs[8];
    pairs[HID_MAPPING_ATTACK] =
        MappingPair(HID_MAPPING_ATTACK, "ATTACK");
    pairs[HID_MAPPING_SPRINT] =
        MappingPair(HID_MAPPING_SPRINT, "SPRINT");
    CHID::m_MappingPairs = {8, 8, pairs};

    TestKeyboard kb("ButtonsKeyboard");
    CHECK(g_spriteCtorCalls == 1);
    CHECK(g_loadDbCalls == 1 && g_unloadDbCalls == 1);
    CHECK_STR(g_textureName, "ButtonsKeyboard");
    CHECK(kb.m_Sprite.m_pTexture != nullptr);
    CHECK(kb.m_Mappings.numEntries == 0);
    CHECK(kb.m_nNumTextQueued == 0);
    CHECK(kb.m_QueuedText[0].m_Mapping ==
          static_cast<HIDMapping>(-1));
    CHECK(kb.InternalGetInputType() == HID_INPUT_TYPE_KEYBOARD);

    // KeyPairs: 98 entries, KK_AT absent.
    CHECK(CHIDKeyboard::m_KeyPairs.numEntries == 98);
    CHECK_STR(CHIDKeyboard::GetTagName(KK_ESCAPE), "KEY_ESC");
    CHECK_STR(CHIDKeyboard::GetTagName(KK_W), "KEY_W");
    CHECK_STR(CHIDKeyboard::GetTagName(KK_NPPERIOD), "KEY_NPR");
    CHECK_STR(CHIDKeyboard::GetTagName(KK_AT), "KEY_UNK");
    CHECK_STR(CHIDKeyboard::GetTagName(KK_MAX), "KEY_UNK");
    CHIDKeyboard::GetMappingString(KK_SPACE);
    CHECK_STR(g_lastTextTag, "KEY_SPC");

    kb.AddMapping(KK_W, HID_MAPPING_ATTACK, false,
                  LEFT_MOUSE_BUTTON);
    kb.AddMapping(KK_S, HID_MAPPING_ATTACK, true,
                  LEFT_MOUSE_BUTTON);
    kb.AddMapping(KK_MAX, HID_MAPPING_SPRINT, false,
                  MOUSE_WHEEL_FORWARD);
    kb.AddMapping(KK_MAX, HID_MAPPING_JUMP, false,
                  RIGHT_MOUSE_BUTTON);
    CHECK(kb.m_Mappings.numEntries == 4);
    CHECK(kb.InternalImplements(HID_MAPPING_ATTACK));
    CHECK(!kb.InternalImplements(HID_MAPPING_CROUCH));
    CHECK(kb.InternalReplaces(HID_MAPPING_ATTACK));
    CHECK(!kb.InternalReplaces(HID_MAPPING_MAGNET));
    CHECK(!kb.InternalReplaces(HID_MAPPING_DROP_CRANE));
    CHECK(!kb.InternalReplaces(HID_MAPPING_GYM_ACTION));
    CHECK(!kb.InternalReplaces(HID_MAPPING_HELICOPTER_MAGNET_UP));
    CCheat::m_bShowMappings = true;
    CHECK(!kb.InternalReplaces(HID_MAPPING_ATTACK));
    CCheat::m_bShowMappings = false;

    // Pressed/released: state 2 pressed, 0 released, 1 neither.
    float value = -99.0f;
    g_keyState[KK_W] = 2;
    g_keyState[KK_S] = 1;
    CHECK(kb.InternalIsPressed(HID_MAPPING_ATTACK, &value));
    CHECK(value == 1.0f);
    g_keyState[KK_W] = 1;
    g_keyState[KK_S] = 2;
    CHECK(kb.InternalIsPressed(HID_MAPPING_ATTACK, &value));
    CHECK(value == -1.0f); // negated entry
    g_keyState[KK_S] = 1;
    CHECK(!kb.InternalIsPressed(HID_MAPPING_ATTACK, &value));
    CHECK(value == 0.0f);
    CHECK(!kb.InternalIsReleased(HID_MAPPING_ATTACK));
    g_keyState[KK_W] = 0;
    CHECK(kb.InternalIsReleased(HID_MAPPING_ATTACK));
    // Quirk: IsJustPressed dispatches IsReleased.
    CHECK(kb.InternalIsJustPressed(HID_MAPPING_ATTACK));
    g_keyState[KK_W] = 2;
    CHECK(!kb.InternalIsJustPressed(HID_MAPPING_ATTACK));

    // Mouse button + wheel.
    g_pointerButton[RIGHT_MOUSE_BUTTON] = 2;
    CHECK(kb.InternalIsPressed(HID_MAPPING_JUMP, &value));
    g_pointerButton[RIGHT_MOUSE_BUTTON] = 0;
    CHECK(kb.InternalIsReleased(HID_MAPPING_JUMP));
    g_wheel = 1.0f;
    CHECK(kb.InternalIsPressed(HID_MAPPING_SPRINT, nullptr));
    CHECK(kb.InternalIsReleased(HID_MAPPING_SPRINT));
    g_wheel = -1.0f;
    CHECK(!kb.InternalIsPressed(HID_MAPPING_SPRINT, nullptr));
    g_wheel = 0.0f;
    CHECK(kb.InternalGetMappingWeight(HID_MAPPING_SPRINT) ==
          0.25f);
    CHECK(kb.InternalGetMappingWeight(HID_MAPPING_ATTACK) ==
          1.0f);
    CHECK(kb.InternalGetMappingWeight(HID_MAPPING_CROUCH) ==
          1.0f);

    // Double-tap + cache analog.
    g_time = 10.0;
    g_keyState[KK_W] = 0;
    g_keyState[KK_S] = 2;
    kb.InternalCacheAnalogValues(0);
    CHECK(kb.m_Mappings.dataPtr[0].fLastReleaseTime == 10.0f);
    CHECK(kb.m_Mappings.dataPtr[1].fLastReleaseTime == 0.0f);
    // Mouse entries never get a release time (quirk).
    CHECK(kb.m_Mappings.dataPtr[2].fLastReleaseTime == 0.0f);
    g_time = 10.2;
    CHECK(kb.InternalIsDoubleTapped(HID_MAPPING_ATTACK));
    g_time = 10.5;
    CHECK(!kb.InternalIsDoubleTapped(HID_MAPPING_ATTACK));

    // GetMappingString variants.
    kb.GetMappingString(HID_MAPPING_ATTACK, false);
    CHECK_STR(g_lastTextTag, "KEY_W");
    kb.GetMappingString(HID_MAPPING_SPRINT, false);
    CHECK_STR(g_lastTextTag, "KEY_WFD");
    kb.GetMappingString(HID_MAPPING_CROUCH, false);
    CHECK_STR(g_lastTextTag, "KEY_UNK");

    // ReplaceMapping rewrites matching mapping+negate only.
    kb.ReplaceMapping(HID_MAPPING_ATTACK, KK_Q, false,
                      MIDDLE_MOUSE_BUTTON);
    CHECK(kb.m_Mappings.dataPtr[0].key == KK_Q);
    CHECK(kb.m_Mappings.dataPtr[0].MouseButton ==
          MIDDLE_MOUSE_BUTTON);
    CHECK(kb.m_Mappings.dataPtr[1].key == KK_S);

    // DrawHelpIcon: uv.left/bottom 0 queues text.
    kb.InternalDrawHelpIcon("x", HID_MAPPING_ATTACK, 100.0f,
                            50.0f, 40.0f, 200, false);
    CHECK(g_drawCalls == 1);
    CHECK(g_drawRect.left == 104.0f);
    CHECK(g_drawRect.top == 86.0f);
    CHECK(g_drawRect.right == 136.0f);
    CHECK(g_drawRect.bottom == 54.0f);
    CHECK(g_drawAlpha == 200);
    CHECK(g_drawUV[0] == 0.0f && g_drawUV[1] == 0.0f &&
          g_drawUV[2] == 0.5f && g_drawUV[5] == 0.25f);
    CHECK(kb.m_nNumTextQueued == 1);
    CHECK(kb.m_QueuedText[0].m_fX == 104.0f);
    CHECK(kb.m_QueuedText[0].m_fHeight == 32.0f);
    kb.uv = CRect(0.1f, 0.25f, 0.5f, 0.2f);
    kb.InternalDrawHelpIcon("x", HID_MAPPING_ATTACK, 0, 0, 40,
                            255, false);
    CHECK(kb.m_nNumTextQueued == 1); // not queued
    // GetHelpSprite pos/size quirk.
    CVector2D pos, size;
    CHECK(kb.InternalGetHelpSprite("x", HID_MAPPING_ATTACK, &pos,
                                   &size) == &kb.m_Sprite);
    CHECK(pos.x == 0.1f && pos.y == 0.2f);
    CHECK(size.x == 0.5f && size.y == 0.25f);
    CHECK(kb.InternalGetHelpSprite("x", HID_MAPPING_ATTACK,
                                   nullptr, nullptr) ==
          &kb.m_Sprite);

    // Flush: entry 0 now KK_Q; queued mapping ATTACK negate
    // false matches it. Print coords include the -m_fX/2 quirk.
    g_fontCalls.clear();
    kb.InternalFlushQueuedText();
    CHECK(kb.m_nNumTextQueued == 0);
    CHECK_STR(g_lastTextTag, "KEY_Q");
    CHECK(g_centreSize == 1280.0f);
    CHECK(g_printX == 114.0f);
    CHECK(g_printY == 54.0f + 10.0f - 52.0f);
    CHECK(g_fontCalls.size() == 3);
    kb.QueueTextRender(HID_MAPPING_ATTACK, 1, 2, 3, 4, false);
    CHECK(kb.m_nNumTextQueued == 1);
    kb.InternalRemoveQueuedText();
    CHECK(kb.m_nNumTextQueued == 0);

    // Save.
    g_written.clear();
    kb.SaveMappingsToDisk();
    CHECK(g_written.find("; Key, Mapping, Negate") == 0);
    CHECK(g_written.find("KEY_Q ATTACK NO\n") !=
          std::string::npos);
    CHECK(g_written.find("KEY_S ATTACK YES\n") !=
          std::string::npos);
    CHECK(g_written.find("KEY_WFD SPRINT NO\n") !=
          std::string::npos);
    CHECK_STR(g_lastDir, "");

    // Load: comments/unknown skipped, KEY_WBD quirk -1.
    g_lines = {
        "; Key, Mapping, Negate (used internally)",
        "KEY_W ATTACK NO",
        "KEY_LMB SPRINT YES",
        "KEY_WBD JUMP NO",
        "KEY_NOPE ATTACK NO",
        "KEY_A CROUCH NO",
        "",
    };
    CHECK(kb.LoadMappingsFromDisk(true));
    CHECK(kb.m_Mappings.numEntries == 4);
    CHECK(kb.m_Mappings.dataPtr[0].key == KK_W);
    CHECK(kb.m_Mappings.dataPtr[1].key == KK_MAX);
    CHECK(kb.m_Mappings.dataPtr[1].MouseButton ==
          LEFT_MOUSE_BUTTON);
    CHECK(kb.m_Mappings.dataPtr[1].bNegate);
    CHECK(kb.m_Mappings.dataPtr[2].MouseButton ==
          static_cast<MouseButtons>(-1));
    CHECK(kb.m_Mappings.dataPtr[3].key == KK_MAX);
    CHECK(kb.m_Mappings.dataPtr[3].MouseButton ==
          MOUSE_WHEEL_BACKWARD);
    g_fileExists = false;
    CHECK(!kb.LoadMappingsFromDisk(false));
    CHECK_STR(g_lastDir, "");
    g_fileExists = true;

    // RestoreDefaultMappings: instance 0 + keyboard type only.
    CHID::m_pInstance[0] = &kb;
    CHIDKeyboard::RestoreDefaultMappings();
    CHECK(kb.doDefaultCalls == 1);
    g_inputType = HID_INPUT_TYPE_TOUCH;
    CHIDKeyboard::RestoreDefaultMappings();
    CHECK(kb.doDefaultCalls == 1);
    g_inputType = HID_INPUT_TYPE_KEYBOARD;
    CHID::m_pInstance[0] = nullptr;
    CHIDKeyboard::RestoreDefaultMappings();
    CHECK(kb.doDefaultCalls == 1);
    kb.CHIDKeyboard::DoDefaultMappings(); // base body is empty

    if (failures == 0)
        std::printf("test_hid_keyboard: all checks passed\n");
    return failures ? 1 : 0;
}
