#include "TxdLoadFree.h"

#include "../Core/Directory.h"  // CDirectory (canonical)
#include "../Core/FileMgr.h"    // CFileMgr (canonical)
#include "../Core/Skeleton.h"   // RsGlobal / RsGlobalType (canonical)
#include "../Core/Timer.h"      // CTimer (canonical)
#include "../HUD/LoadingScreen.h" // CLoadingScreen (canonical);
                                  // Sprite2d.h via it: CSprite2d /
                                  // CRGBA / CRect (canonical)

// TxdLoad.cpp reimplementation; see TxdLoadFree.h for
// status/labels. Already reversed elsewhere and declared in the
// canonical headers above: RwTextureDestroy,
// RwTexDictionaryCreate/Destroy/AddTexture/ForAllTextures
// (RwTexture.h), RwStreamFindChunk (RwBinary.h), CTimer cycle
// counters, CFileMgr::OpenFile/CloseFile, CDirectory(int),
// CLoadingScreen::RenderSplash, CSprite2d::DrawRect, CRGBA ctor,
// RsGlobal, RwEngineInstance.

// ---- externals (other TUs, mangling TERAMATI) --------------------
// bastream.cpp / platform layer, not yet reversed in this repo.
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
int32 OS_FileRead(void* file, void* data, int32 size);
// handy.cpp / Core/Main.cpp, reversed in Handy.cpp / MainFree.cpp;
// declared locally (their headers cannot be included here, see
// TxdLoadFree.h). Signatures identical to those headers.
void DefinedState2d();
bool DoRWStuffStartOfFrame(int16 r1, int16 g1, int16 b1, int16 r2,
                           int16 g2, int16 b2, int16 a);
void DoRWStuffEndOfFrame(bool noSwap);
void LoadingScreen(const char* msg, const char* msg2,
                   const char* msg3);

// CFont (HUD/Font.h) and CPad (Core/Pad.h) through asm-labelled
// externs: including either header next to Sprite2d.h redefines
// CRGBA/CRect/CSprite2d resp. CVector2D. uint8 args mangle 'h',
// bool 'b' (TERAMATI); SetColor takes CRGBA by value, which the
// user ctor/dtor makes pass by invisible reference, as in the
// original. GetPad's result is only fed back as `this`.
void ext_CFontInitPerFrame() asm("_ZN5CFont12InitPerFrameEv");
void ext_CFontSetBackground(uint8 on, uint8 outline)
    asm("_ZN5CFont13SetBackgroundEhh");
void ext_CFontSetProportional(uint8 on) asm("_ZN5CFont15SetProportionalEh");
void ext_CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
void ext_CFontSetWrapx(float wrap) asm("_ZN5CFont8SetWrapxEf");
void ext_CFontSetOrientation(uint8 orientation)
    asm("_ZN5CFont14SetOrientationEh");
void ext_CFontSetColor(CRGBA colour) asm("_ZN5CFont8SetColorE5CRGBA");
void ext_CFontSetFontStyle(uint8 style) asm("_ZN5CFont12SetFontStyleEh");
void ext_CFontPrintString(float x, float y, uint16* str)
    asm("_ZN5CFont11PrintStringEffPt");
void ext_CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void ext_CPadUpdatePads() asm("_ZN4CPad10UpdatePadsEv");
void* ext_CPadGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
bool ext_CPadGetEscapeJustDown(void* pad) asm("_ZN4CPad17GetEscapeJustDownEv");
// CText::Get on the plain-symbol TheText (see TxdLoadFree.h).
extern char ext_TheText[] asm("TheText");
uint16* ext_CTextGet(void* text, const char* key)
    asm("_ZN5CText3GetEPKc");

// ---- globals ------------------------------------------------------
float texLoadTime;  // 0xD2854C
int32 texNumLoaded; // 0xD28550
static int32 numberTextures;  // 0x88F620 (_ZL14numberTextures)
static uint32 streamPosition; // 0xD28560 (_ZL14streamPosition)

// Stream word at +0x10 saved by Read1 / diffed by Read2 (TERAMATI
// offset/width; field name BELUM TERBUKTI).
static uint32& StreamWord(RwStream* stream) {
    return *reinterpret_cast<uint32*>(reinterpret_cast<char*>(stream) +
                                      0x10);
}

using NativeTextureReadFn = RwBool (*)(RwStream* stream,
                                       RwTexture** texture,
                                       uint32 length);

// 0x6F8168
RwTexture* destroyTexture(RwTexture* texture, void* /*data*/) {
    RwTextureDestroy(texture);
    return nullptr;
}

// 0x6F8180
RwTexture* RwTextureGtaStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 0x15, &length, &version))
        return nullptr;
    const uint32 startCycles = CTimer::GetCurrentTimeInCycles();
    const uint32 startPerMs = CTimer::GetCyclesPerMillisecond();
    RwTexture* texture = nullptr; // uninitialised in the original
    auto nativeRead = *reinterpret_cast<NativeTextureReadFn*>(
        static_cast<char*>(RwEngineInstance) + 0x150);
    if (!nativeRead(stream, &texture, length))
        return nullptr;
    if (gGameState == 8) {
        const float startMs = static_cast<float>(startCycles) /
                              static_cast<float>(startPerMs);
        const float endMs =
            static_cast<float>(CTimer::GetCurrentTimeInCycles()) /
            static_cast<float>(CTimer::GetCyclesPerMillisecond());
        texLoadTime = (texLoadTime * static_cast<float>(texNumLoaded) +
                       (endMs - startMs)) /
                      static_cast<float>(texNumLoaded + 1);
        ++texNumLoaded;
    }
    if (texture) {
        const uint32 filter = texture->filterAddressing & 0xFF;
        if (filter == 3)
            texture->filterAddressing =
                (texture->filterAddressing & 0xFFFFFF00u) | 4;
        else if (filter == 1)
            texture->filterAddressing =
                (texture->filterAddressing & 0xFFFFFF00u) | 2;
    }
    return texture;
}

// Shared failure path of the three dictionary readers: destroy
// (only the first, see destroyTexture) textures, then the dict.
static RwTexDictionary* FailDict(RwTexDictionary* dict) {
    RwTexDictionaryForAllTextures(dict, destroyTexture, nullptr);
    RwTexDictionaryDestroy(dict);
    return nullptr;
}

// Type-1 chunk + raw count read shared by Read / Read1. The count
// slot is 4 bytes; the original reads the raw chunk length into
// it (quirk). Returns false on missing chunk / short read.
static bool ReadTextureCount(RwStream* stream, uint16& numTextures) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return false;
    uint32 slot = 0; // uninitialised past the count in the original
    if (RwStreamRead(stream, &slot, length) != length)
        return false;
    numTextures = static_cast<uint16>(slot);
    return true;
}

// 0x6F82A8
RwTexDictionary* RwTexDictionaryGtaStreamRead(RwStream* stream) {
    uint16 numTextures;
    if (!ReadTextureCount(stream, numTextures))
        return nullptr;
    RwTexDictionary* dict = RwTexDictionaryCreate();
    if (!dict)
        return nullptr;
    while (true) {
        const uint16 remaining = numTextures;
        numTextures = static_cast<uint16>(remaining - 1);
        if (!remaining)
            break;
        RwTexture* texture = RwTextureGtaStreamRead(stream);
        if (!texture)
            return FailDict(dict);
        RwTexDictionaryAddTexture(dict, texture);
    }
    return dict;
}

// 0x6F835C
RwTexDictionary* RwTexDictionaryGtaStreamRead1(RwStream* stream) {
    numberTextures = 0;
    uint16 numTextures;
    if (!ReadTextureCount(stream, numTextures))
        return nullptr;
    RwTexDictionary* dict = RwTexDictionaryCreate();
    if (!dict)
        return nullptr;
    numberTextures = numTextures >> 1;
    if (numberTextures < numTextures) {
        while (true) {
            RwTexture* texture = RwTextureGtaStreamRead(stream);
            if (!texture)
                return FailDict(dict);
            RwTexDictionaryAddTexture(dict, texture);
            numTextures = static_cast<uint16>(numTextures - 1);
            if (!(numberTextures < numTextures))
                break;
        }
    }
    numberTextures = numTextures;
    streamPosition = StreamWord(stream);
    return dict;
}

// 0x6F8450
RwTexDictionary* RwTexDictionaryGtaStreamRead2(RwStream* stream,
                                              RwTexDictionary* dict) {
    RwStreamSkip(stream, streamPosition - StreamWord(stream));
    while (true) {
        const int32 remaining = numberTextures;
        numberTextures = remaining - 1;
        if (!remaining)
            break;
        RwTexture* texture = RwTextureGtaStreamRead(stream);
        if (!texture)
            return FailDict(dict);
        RwTexDictionaryAddTexture(dict, texture);
    }
    return dict;
}

// 0x6F84E4
void ReadVideoCardCapsFile(uint32& a, uint32& b, uint32& c,
                           uint32& d) {
    a = b = c = d = 0xFFFFFFFFu;
    const unsigned long long file =
        CFileMgr::OpenFile("DATA\\CAPS.DAT", "rb");
    if (!file)
        return;
    OS_FileRead(reinterpret_cast<void*>(file), &a, 4);
    OS_FileRead(reinterpret_cast<void*>(file), &b, 4);
    OS_FileRead(reinterpret_cast<void*>(file), &c, 4);
    OS_FileRead(reinterpret_cast<void*>(file), &d, 4);
    CFileMgr::CloseFile(file);
}

// 0x6F85A4
bool CanVideoCardDoDXT() { return true; }

// 0x6F85AC
bool CheckVideoCardCaps() { return true; }

// 0x6F85B4
void WriteVideoCardCapsFile() {}

// 0x6F85B8. Rect/colour constants and the 640x448 design space
// are TERAMATI (rodata floats); field order left/top/right/bottom
// per CRect. Note top > bottom in the first two rects, as stored.
void ConvertingTexturesScreen(uint32 done, uint32 total,
                              const char* textKey) {
    if (!DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255))
        return;
    ext_CFontInitPerFrame();
    DefinedState2d();
    CLoadingScreen::RenderSplash();
    const float progress =
        static_cast<float>(done) / static_cast<float>(total);
    const float width = static_cast<float>(RsGlobal.maximumWidth);
    const float height = static_cast<float>(RsGlobal.maximumHeight);
    const float sx = width / 640.0f;
    const float sy = height / 448.0f;
    CSprite2d::DrawRect(
        CRect(sx * 200.0f, sy * 248.0f, sx * 440.0f, sy * 240.0f),
        CRGBA(64, 64, 64, 255));
    CSprite2d::DrawRect(
        CRect(sx * 200.0f, sy * 248.0f,
              sx * (progress * 240.0f + 200.0f), sy * 240.0f),
        CRGBA(255, 217, 106, 255));
    CSprite2d::DrawRect(
        CRect(sx * 120.0f, height + sy * -220.0f, width - sx * 120.0f,
              sy * 150.0f),
        CRGBA(50, 50, 50, 210));
    ext_CFontSetBackground(0, 0);
    ext_CFontSetProportional(1);
    ext_CFontSetScale(static_cast<float>((height / 448.0f) * 0.7));
    ext_CFontSetWrapx(width - sx * 170.0f);
    ext_CFontSetOrientation(1);
    ext_CFontSetColor(CRGBA(255, 217, 106, 255));
    ext_CFontSetFontStyle(1);
    ext_CFontPrintString(sx * 170.0f, sy * 160.0f, ext_CTextGet(ext_TheText, textKey));
    ext_CFontRenderFontBuffer();
    DoRWStuffEndOfFrame(false);
}

// 0x6F8854
void DealWithTxdWriteError(uint32 done, uint32 total,
                           const char* textKey) {
    while (true) {
        if (!RsGlobal.quit) {
            ConvertingTexturesScreen(done, total, textKey);
            ext_CPadUpdatePads();
            const bool escape = ext_CPadGetEscapeJustDown(ext_CPadGetPad(0));
            if (!RsGlobal.quit && !escape)
                continue;
        }
        RsGlobal.quit = 0;
        LoadingScreen(nullptr, nullptr, nullptr);
        RsGlobal.quit = 1;
        return;
    }
}

// 0x6F88DC
bool CreateTxdImageForVideoCard() {
    new CDirectory(5000); // leaked, never stored (quirk)
    return true;
}
