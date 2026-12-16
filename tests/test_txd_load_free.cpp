// Host tests for TxdLoadFree (RwStuff/TxdLoad.cpp). No device, no
// game process. Symbols already reversed elsewhere are stubbed
// weak at the front so this TU links standalone; the
// not-yet-reversed base externals (RwStreamRead/Skip, OS_FileRead,
// gGameState storage) get strong recording fakes with the
// original symbol names.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/Directory.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/Skeleton.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/LoadingScreen.h"
#include "../source/game/Renderer/TxdLoadFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

#define WEAK __attribute__((weak))

// ---- recording state ----------------------------------------------
struct FakeDict {
    std::vector<RwTexture*> textures;
};
static std::vector<FakeDict> g_dictPool;
static std::vector<RwTexture*> g_destroyedTextures;
static std::vector<RwTexDictionary*> g_destroyedDicts;
static bool g_createFails = false;
static std::vector<std::pair<bool, uint32>> g_chunks; // ok, length
static size_t g_chunkIdx = 0;
static std::vector<uint32> g_chunkTypes;
static std::vector<uint32> g_cycles;
static size_t g_cycleIdx = 0;
static uint32 g_cyclesPerMs = 10;
static std::string g_log;
static std::vector<CRect> g_rects;
static std::vector<CRGBA> g_rectColours;
static float g_fontScale = 0, g_fontWrap = 0;
static float g_printX = 0, g_printY = 0;
static uint16* g_printStr = nullptr;
static uint16 g_gxtBuf[4] = {65, 0, 0, 0};
static std::string g_gxtKey;
static CRGBA g_fontColour{0, 0, 0, 0};
static bool g_startFrameOk = true;
static int g_startFrameCalls = 0, g_endFrameCalls = 0;
static int g_loadingScreenCalls = 0;
static std::vector<bool> g_escapeQueue;
static size_t g_escapeIdx = 0;
static int g_updatePadsCalls = 0;
static std::string g_openName, g_openMode;
static unsigned long long g_openResult = 0;
static int g_closeCalls = 0;
static int g_dirCtorSize = -1;
static void* g_dirCtorThis = nullptr;

// ---- weak stubs: already reversed elsewhere ------------------------
extern "C" {
WEAK void* RwEngineInstance = nullptr;
}
WEAK RsGlobalType RsGlobal asm("RsGlobal");
WEAK char g_theTextStorage[0xAB0] asm("TheText");

WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}

WEAK RwBool RwTextureDestroy(RwTexture* texture) {
    g_destroyedTextures.push_back(texture);
    return 1;
}
WEAK RwTexDictionary* RwTexDictionaryCreate() {
    if (g_createFails)
        return nullptr;
    g_dictPool.push_back(FakeDict{});
    return reinterpret_cast<RwTexDictionary*>(&g_dictPool.back());
}
WEAK RwBool RwTexDictionaryDestroy(RwTexDictionary* dict) {
    g_destroyedDicts.push_back(dict);
    return 1;
}
WEAK RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                          RwTexture* texture) {
    reinterpret_cast<FakeDict*>(dict)->textures.push_back(texture);
    return texture;
}
WEAK const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*cb)(RwTexture* texture, void* data), void* data) {
    // Mirrors the real iteration: nullptr from cb stops the walk.
    for (RwTexture* texture :
         reinterpret_cast<const FakeDict*>(dict)->textures)
        if (!cb(texture, data))
            break;
    return dict;
}
WEAK RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32* length,
                              uint32* version) {
    g_chunkTypes.push_back(type);
    if (g_chunkIdx >= g_chunks.size())
        return 0;
    auto [ok, len] = g_chunks[g_chunkIdx++];
    if (ok) {
        *length = len;
        *version = 0x36003;
    }
    return ok ? 1 : 0;
}
WEAK uint32 CTimer::GetCurrentTimeInCycles() {
    return g_cycleIdx < g_cycles.size() ? g_cycles[g_cycleIdx++] : 0;
}
WEAK uint32 CTimer::GetCyclesPerMillisecond() { return g_cyclesPerMs; }
WEAK unsigned long long CFileMgr::OpenFile(const char* name,
                                           const char* mode) {
    g_openName = name;
    g_openMode = mode;
    return g_openResult;
}
WEAK int32 CFileMgr::CloseFile(unsigned long long) {
    ++g_closeCalls;
    return 0;
}
WEAK CDirectory::CDirectory(int32 size) {
    g_dirCtorSize = size;
    g_dirCtorThis = this;
}
WEAK void CLoadingScreen::RenderSplash() { g_log += "splash;"; }
WEAK void CSprite2d::DrawRect(CRect const& rect, CRGBA const& colour) {
    g_rects.push_back(rect);
    g_rectColours.push_back(colour);
    g_log += "rect;";
}
WEAK bool DoRWStuffStartOfFrame(int16, int16, int16, int16, int16,
                                int16, int16 a) {
    ++g_startFrameCalls;
    CHECK(a == 255);
    g_log += "start;";
    return g_startFrameOk;
}
WEAK void DoRWStuffEndOfFrame(bool noSwap) {
    ++g_endFrameCalls;
    CHECK(!noSwap);
    g_log += "end;";
}
WEAK void DefinedState2d() { g_log += "defined2d;"; }
WEAK void LoadingScreen(const char* a, const char* b, const char* c) {
    ++g_loadingScreenCalls;
    CHECK(!a && !b && !c);
    CHECK(RsGlobal.quit == 0); // cleared before the call
}

WEAK void ext_CFontInitPerFrame() asm("_ZN5CFont12InitPerFrameEv");
WEAK void ext_CFontInitPerFrame() { g_log += "fontinit;"; }
WEAK void ext_CFontSetBackground(uint8, uint8)
    asm("_ZN5CFont13SetBackgroundEhh");
WEAK void ext_CFontSetBackground(uint8 on, uint8 outline) {
    CHECK(on == 0 && outline == 0);
}
WEAK void ext_CFontSetProportional(uint8) asm("_ZN5CFont15SetProportionalEh");
WEAK void ext_CFontSetProportional(uint8 on) { CHECK(on == 1); }
WEAK void ext_CFontSetScale(float) asm("_ZN5CFont8SetScaleEf");
WEAK void ext_CFontSetScale(float scale) { g_fontScale = scale; }
WEAK void ext_CFontSetWrapx(float) asm("_ZN5CFont8SetWrapxEf");
WEAK void ext_CFontSetWrapx(float wrap) { g_fontWrap = wrap; }
WEAK void ext_CFontSetOrientation(uint8) asm("_ZN5CFont14SetOrientationEh");
WEAK void ext_CFontSetOrientation(uint8 o) { CHECK(o == 1); }
WEAK void ext_CFontSetColor(CRGBA) asm("_ZN5CFont8SetColorE5CRGBA");
WEAK void ext_CFontSetColor(CRGBA colour) { g_fontColour = colour; }
WEAK void ext_CFontSetFontStyle(uint8) asm("_ZN5CFont12SetFontStyleEh");
WEAK void ext_CFontSetFontStyle(uint8 style) { CHECK(style == 1); }
WEAK void ext_CFontPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
WEAK void ext_CFontPrintString(float x, float y, uint16* str) {
    g_printX = x;
    g_printY = y;
    g_printStr = str;
    g_log += "print;";
}
WEAK void ext_CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
WEAK void ext_CFontRenderFontBuffer() { g_log += "renderfont;"; }
WEAK void ext_CPadUpdatePads() asm("_ZN4CPad10UpdatePadsEv");
WEAK void ext_CPadUpdatePads() { ++g_updatePadsCalls; }
WEAK void* ext_CPadGetPad(int32) asm("_ZN4CPad6GetPadEi");
static char g_padStorage[16];
WEAK void* ext_CPadGetPad(int32 pad) {
    CHECK(pad == 0);
    return g_padStorage;
}
WEAK bool ext_CPadGetEscapeJustDown(void*) asm("_ZN4CPad17GetEscapeJustDownEv");
WEAK bool ext_CPadGetEscapeJustDown(void* pad) {
    CHECK(pad == g_padStorage);
    return g_escapeIdx < g_escapeQueue.size()
               ? g_escapeQueue[g_escapeIdx++]
               : true;
}
WEAK uint16* ext_CTextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
WEAK uint16* ext_CTextGet(void* text, const char* key) {
    CHECK(text == g_theTextStorage);
    g_gxtKey = key;
    return g_gxtBuf;
}

// ---- strong fakes: not-yet-reversed base externals -----------------
extern "C" {
uint32 gGameState = 0;
}
static uint16 g_streamCount = 0;
static bool g_streamReadShort = false;
static std::vector<uint32> g_skips;
uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    std::memset(buffer, 0, length < 4 ? length : 4);
    std::memcpy(buffer, &g_streamCount, sizeof(g_streamCount));
    return g_streamReadShort ? length - 1 : length;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    g_skips.push_back(length);
    return stream;
}
static uint32 g_capsValues[4] = {11, 22, 33, 44};
static int g_capsIdx = 0;
int32 OS_FileRead(void* file, void* data, int32 size) {
    CHECK(reinterpret_cast<unsigned long long>(file) == g_openResult);
    CHECK(size == 4);
    std::memcpy(data, &g_capsValues[g_capsIdx++], 4);
    return 4;
}

// ---- native texture read through the engine table ------------------
static std::vector<RwTexture*> g_nativeQueue;
static size_t g_nativeIdx = 0;
static int g_nativeCalls = 0;
static RwBool NativeRead(RwStream*, RwTexture** texture, uint32 length) {
    ++g_nativeCalls;
    CHECK(length == 0x40);
    if (g_nativeIdx >= g_nativeQueue.size())
        return 0;
    *texture = g_nativeQueue[g_nativeIdx++];
    return *texture ? 1 : 0;
}
alignas(16) static char g_engine[0x160];

struct FakeStream {
    char pad[0x10];
    uint32 word;
};
static RwTexture g_textures[32];

static void Reset() {
    g_dictPool.clear();
    g_destroyedTextures.clear();
    g_destroyedDicts.clear();
    g_createFails = false;
    g_chunks.clear();
    g_chunkIdx = 0;
    g_chunkTypes.clear();
    g_cycles.clear();
    g_cycleIdx = 0;
    g_log.clear();
    g_rects.clear();
    g_rectColours.clear();
    g_startFrameOk = true;
    g_startFrameCalls = g_endFrameCalls = 0;
    g_loadingScreenCalls = 0;
    g_escapeQueue.clear();
    g_escapeIdx = 0;
    g_updatePadsCalls = 0;
    g_openResult = 0;
    g_closeCalls = 0;
    g_capsIdx = 0;
    g_streamReadShort = false;
    g_skips.clear();
    g_nativeQueue.clear();
    g_nativeIdx = 0;
    g_nativeCalls = 0;
    gGameState = 0;
    texLoadTime = 0;
    texNumLoaded = 0;
    RsGlobal.quit = 0;
    for (auto& t : g_textures)
        t.filterAddressing = 2;
}
static void QueueTextures(int n) {
    for (int i = 0; i < n; ++i) {
        g_chunks.push_back({true, 0x40});
        g_nativeQueue.push_back(&g_textures[i]);
    }
}

int main() {
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<void**>(g_engine + 0x150) =
        reinterpret_cast<void*>(&NativeRead);
    RwEngineInstance = g_engine;
    FakeStream stream{};
    RwStream* s = reinterpret_cast<RwStream*>(&stream);

    // destroyTexture: destroys, returns nullptr.
    Reset();
    CHECK(destroyTexture(&g_textures[0], nullptr) == nullptr);
    CHECK(g_destroyedTextures.size() == 1);

    // RwTextureGtaStreamRead: missing chunk / native failure.
    Reset();
    g_chunks.push_back({false, 0});
    CHECK(RwTextureGtaStreamRead(s) == nullptr);
    CHECK(g_nativeCalls == 0);
    Reset();
    g_chunks.push_back({true, 0x40});
    g_nativeQueue.push_back(nullptr);
    CHECK(RwTextureGtaStreamRead(s) == nullptr);

    // Filter low-byte upgrade, upper bytes preserved.
    Reset();
    QueueTextures(4);
    g_textures[0].filterAddressing = 0x1101;
    g_textures[1].filterAddressing = 0x1103;
    g_textures[2].filterAddressing = 0x1102;
    g_textures[3].filterAddressing = 0x1104;
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[0]);
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[1]);
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[2]);
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[3]);
    CHECK(g_textures[0].filterAddressing == 0x1102);
    CHECK(g_textures[1].filterAddressing == 0x1104);
    CHECK(g_textures[2].filterAddressing == 0x1102);
    CHECK(g_textures[3].filterAddressing == 0x1104);
    CHECK(g_chunkTypes == std::vector<uint32>({0x15, 0x15, 0x15, 0x15}));

    // Timing fold only while gGameState == 8.
    Reset();
    gGameState = 8;
    texLoadTime = 100.0f;
    texNumLoaded = 1;
    g_cycles = {1000, 3000}; // 100ms -> 300ms at 10 cycles/ms
    QueueTextures(1);
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[0]);
    CHECK_F(texLoadTime, 150.0f); // (100*1 + 200) / 2
    CHECK(texNumLoaded == 2);
    Reset();
    gGameState = 7;
    texLoadTime = 100.0f;
    texNumLoaded = 1;
    g_cycles = {1000, 3000};
    QueueTextures(1);
    CHECK(RwTextureGtaStreamRead(s) == &g_textures[0]);
    CHECK_F(texLoadTime, 100.0f);
    CHECK(texNumLoaded == 1);
    CHECK(g_cycleIdx == 1); // start stamp still taken

    // Full dictionary read.
    Reset();
    g_chunks.push_back({true, 4});
    g_streamCount = 2;
    QueueTextures(2);
    RwTexDictionary* dict = RwTexDictionaryGtaStreamRead(s);
    CHECK(dict != nullptr);
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.size() == 2);
    CHECK(g_chunkTypes[0] == 1);

    // Short count read / create failure.
    Reset();
    g_chunks.push_back({true, 4});
    g_streamCount = 2;
    g_streamReadShort = true;
    CHECK(RwTexDictionaryGtaStreamRead(s) == nullptr);
    CHECK(g_dictPool.empty());
    Reset();
    g_chunks.push_back({true, 4});
    g_streamCount = 2;
    g_createFails = true;
    CHECK(RwTexDictionaryGtaStreamRead(s) == nullptr);

    // Texture failure mid-dictionary: only the first texture is
    // destroyed (destroyTexture returns nullptr), dict destroyed.
    Reset();
    g_chunks.push_back({true, 4});
    g_streamCount = 3;
    QueueTextures(2);
    g_chunks.push_back({true, 0x40});
    g_nativeQueue.push_back(nullptr);
    CHECK(RwTexDictionaryGtaStreamRead(s) == nullptr);
    CHECK(g_destroyedTextures.size() == 1);
    CHECK(g_destroyedTextures[0] == &g_textures[0]);
    CHECK(g_destroyedDicts.size() == 1);

    // Split load 10 = 5 + 5, with the stream-word skip in Read2.
    Reset();
    stream.word = 1000;
    g_chunks.push_back({true, 4});
    g_streamCount = 10;
    QueueTextures(5);
    dict = RwTexDictionaryGtaStreamRead1(s);
    CHECK(dict != nullptr);
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.size() == 5);
    stream.word = 900;
    QueueTextures(5);
    CHECK(RwTexDictionaryGtaStreamRead2(s, dict) == dict);
    CHECK(g_skips == std::vector<uint32>({100}));
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.size() == 10);

    // Split load 3 = 2 + 1; split load 0 = 0 + 0 (skip still done).
    Reset();
    stream.word = 50;
    g_chunks.push_back({true, 4});
    g_streamCount = 3;
    QueueTextures(2);
    dict = RwTexDictionaryGtaStreamRead1(s);
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.size() == 2);
    QueueTextures(1);
    CHECK(RwTexDictionaryGtaStreamRead2(s, dict) == dict);
    CHECK(g_skips == std::vector<uint32>({0}));
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.size() == 3);
    Reset();
    stream.word = 77;
    g_chunks.push_back({true, 4});
    g_streamCount = 0;
    dict = RwTexDictionaryGtaStreamRead1(s);
    CHECK(dict != nullptr);
    CHECK(reinterpret_cast<FakeDict*>(dict)->textures.empty());
    stream.word = 70;
    CHECK(RwTexDictionaryGtaStreamRead2(s, dict) == dict);
    CHECK(g_skips == std::vector<uint32>({7}));

    // Read2 failure destroys the dictionary.
    Reset();
    stream.word = 0;
    g_chunks.push_back({true, 4});
    g_streamCount = 2;
    QueueTextures(1);
    dict = RwTexDictionaryGtaStreamRead1(s);
    g_chunks.push_back({true, 0x40});
    g_nativeQueue.push_back(nullptr);
    CHECK(RwTexDictionaryGtaStreamRead2(s, dict) == nullptr);
    CHECK(g_destroyedDicts.size() == 1);

    // Video-card caps file.
    Reset();
    uint32 a = 1, b = 2, c = 3, d = 4;
    ReadVideoCardCapsFile(a, b, c, d);
    CHECK(a == 0xFFFFFFFFu && b == 0xFFFFFFFFu && c == 0xFFFFFFFFu &&
          d == 0xFFFFFFFFu);
    CHECK(g_openName == "DATA\\CAPS.DAT");
    CHECK(g_openMode == "rb");
    CHECK(g_closeCalls == 0);
    Reset();
    g_openResult = 0x1234;
    ReadVideoCardCapsFile(a, b, c, d);
    CHECK(a == 11 && b == 22 && c == 33 && d == 44);
    CHECK(g_closeCalls == 1);
    CHECK(CanVideoCardDoDXT());
    CHECK(CheckVideoCardCaps());
    WriteVideoCardCapsFile();

    // Converting screen, 1280x896 (scale 2x2), half done.
    Reset();
    RsGlobal.maximumWidth = 1280;
    RsGlobal.maximumHeight = 896;
    ConvertingTexturesScreen(1, 2, "KEY");
    CHECK(g_log == "start;fontinit;defined2d;splash;rect;rect;rect;"
                   "print;renderfont;end;");
    CHECK(g_rects.size() == 3);
    CHECK_F(g_rects[0].left, 400);
    CHECK_F(g_rects[0].top, 496);
    CHECK_F(g_rects[0].right, 880);
    CHECK_F(g_rects[0].bottom, 480);
    CHECK(g_rectColours[0].r == 64 && g_rectColours[0].a == 255);
    CHECK_F(g_rects[1].right, 640); // 2 * (200 + 0.5*240)
    CHECK(g_rectColours[1].r == 255 && g_rectColours[1].g == 217 &&
          g_rectColours[1].b == 106);
    CHECK_F(g_rects[2].left, 240);
    CHECK_F(g_rects[2].top, 456); // 896 - 2*220
    CHECK_F(g_rects[2].right, 1040);
    CHECK_F(g_rects[2].bottom, 300);
    CHECK(g_rectColours[2].r == 50 && g_rectColours[2].a == 210);
    CHECK_F(g_fontScale, 1.4f);
    CHECK_F(g_fontWrap, 940);
    CHECK(g_fontColour.r == 255 && g_fontColour.g == 217);
    CHECK_F(g_printX, 340);
    CHECK_F(g_printY, 320);
    CHECK(g_printStr == g_gxtBuf);
    CHECK(g_gxtKey == "KEY");

    // Start-of-frame failure: nothing else happens.
    Reset();
    g_startFrameOk = false;
    ConvertingTexturesScreen(1, 2, "KEY");
    CHECK(g_log == "start;");
    CHECK(g_rects.empty());

    // DealWithTxdWriteError: quit already set.
    Reset();
    RsGlobal.quit = 1;
    DealWithTxdWriteError(1, 2, "KEY");
    CHECK(g_startFrameCalls == 0);
    CHECK(g_loadingScreenCalls == 1);
    CHECK(RsGlobal.quit == 1);

    // Escape on the second pass.
    Reset();
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 448;
    g_escapeQueue = {false, true};
    DealWithTxdWriteError(1, 2, "KEY");
    CHECK(g_startFrameCalls == 2);
    CHECK(g_updatePadsCalls == 2);
    CHECK(g_loadingScreenCalls == 1);
    CHECK(RsGlobal.quit == 1);

    // Leaked CDirectory(5000).
    Reset();
    CHECK(CreateTxdImageForVideoCard());
    CHECK(g_dirCtorSize == 5000);
    CHECK(g_dirCtorThis != nullptr);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
