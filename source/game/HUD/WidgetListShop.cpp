#include "WidgetListShop.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// CWidgetListShop, reversed from libGTASA.so arm64
// 0x37AC04..0x37BD2C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void RenderFontBuffer()
    asm("_ZN5CFont16RenderFontBufferEv"); // 0x6CCEA0
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // 0x6CCE5C
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh"); // 0x6CE760
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
void SpriteDraw(CSprite2d* sprite, CRect const& rect,
                CRGBA const& colour, float u1, float v1, float u2,
                float v2, float u3, float v3, float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
extern char TheText asm("TheText"); // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C
uint16* GxtCharStrcpy(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
uint16* GxtCharStrcat(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
// 0x4EFAE0; only the field at +0x708 is read here (a vehicle
// pointer whose colour-index bytes sit at +0x574/+0x575,
// TERAMATI; the field names are BELUM TERBUKTI).
struct RwRGBA {
    uint8 r, g, b, a;
};
extern RwRGBA VehicleColourTable[128]
    asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE");
void LoadAllTextureDBs()
    asm("_ZN15CTouchInterface17LoadAllTextureDBsEv");
void UnloadAllTextureDBs()
    asm("_ZN15CTouchInterface19UnloadAllTextureDBsEv");
void FileMgrSetDir(char const* dir) asm("_ZN8CFileMgr6SetDirEPKc");
uint64 FileMgrOpenFile(char const* name, char const* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
int32 FileMgrCloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
char* FileLoaderLoadLine(uint64 file)
    asm("_ZN11CFileLoader8LoadLineEy");

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

SFileEntry CWidgetListShop::m_FileEntry[800];

namespace {
// Truncating float->int alpha, no clamping (TERAMATI in Draw).
uint8 Alpha(float value) { return (uint8)(int32)value; }
} // namespace

// 0x37AC04. Base list is localizing, not alphabetized, no
// numbers (TERAMATI); the equipped-item colour keeps the base
// value, the other five row colours are overwritten.
CWidgetListShop::CWidgetListShop(char const* title,
                                 char const* textureName,
                                 WidgetPosition const& pos,
                                 char const** entries,
                                 int32 numEntries, bool showThumbs)
    : CWidgetList(textureName, pos, entries, numEntries, false,
                  true, false) {
    m_nFlags |= 4;
    m_bAlwaysHasSelection = true;
    m_nSelectedItem = 0;
    std::strcpy(m_szTitle, title ? title : "");
    m_fRowHeight = ext::RsGlobal.maximumHeight / 448.0f * 40.0f;
    m_ColorBorder = CRGBA(0, 0, 0, 0);
    m_ColorSelectedItemLeft = CRGBA(255, 255, 255, 64);
    m_ColorSelectedItemRight = CRGBA(255, 255, 255, 32);
    m_ColorEvenItem = CRGBA(255, 255, 255, 0);
    m_ColorOddItem = CRGBA(255, 255, 255, 0);
    m_bShowThumbs = showThumbs;
    // Inlined AssignImages loop (TERAMATI: AssignImage is
    // called directly here, not via AssignImages).
    for (int32 i = 0; i < m_nEntries; i++)
        AssignImage(i);
}

// 0x37AEE0
void CWidgetListShop::AssignImages() {
    for (int32 i = 0; i < m_nEntries; i++)
        AssignImage(i);
}

// 0x37AF3C. Quirk: the shop list re-enables itself every frame
// and the scissor rect extends one row past the screen top
// while starting one row above the bottom (TERAMATI).
void CWidgetListShop::Update() {
    SetEnabled(true);
    CWidgetList::Update();
    m_RectScissor.left = m_RectScreen.left + 2.0f;
    m_RectScissor.top = m_fRowHeight + (m_RectScreen.top - 2.0f);
    m_RectScissor.right = m_RectScreen.right - 2.0f;
    m_RectScissor.bottom = m_RectScreen.bottom + 2.0f - m_fRowHeight;
}

// 0x37AFCC
void CWidgetListShop::Draw() {
    float const screenWidth = (float)ext::RsGlobal.maximumWidth;
    float const screenHeight = (float)ext::RsGlobal.maximumHeight;

    ext::RenderFontBuffer();
    CRect const background(m_RectScreen.left, screenHeight,
                           m_RectScreen.right, 0.0f);
    ext::DrawRect4(background, CRGBA(0, 0, 0, 255),
                   CRGBA(0, 0, 0, 100), CRGBA(0, 0, 0, 255),
                   CRGBA(0, 0, 0, 100));
    CFont::SetBackground(0, 0);
    CFont::SetWrapx(screenWidth);
    CFont::SetOrientation(1);
    // As in the original: divided and re-multiplied by 640.
    CFont::SetCentreSize(screenWidth / 640.0f * 640.0f);
    CFont::SetProportional(1);
    CFont::SetEdge(1);
    CWidgetList::Draw();
    SetScissor(m_RectScissor);

    float const pad = screenWidth / 640.0f * 3.0f;
    float const thumbSize = m_fRowHeight * 0.875f;
    for (int32 i = 0; i < m_nEntries; i++) {
        float const rowBottom =
            m_RectClient.bottom + m_fRowHeight * i;
        if (rowBottom <=
                m_RectScreen.bottom - m_fRowHeight + 2.0f ||
            m_RectClient.bottom + m_fRowHeight * (i + 1) >=
                m_RectScreen.top + m_fRowHeight - 2.0f)
            continue;
        float const fade = GetAlphaAtIndex(i);
        ItemData& item = m_ItemData[i];

        // Thumbnail rect; the fmax against screenWidth*0 is as
        // in the original (TERAMATI).
        float const thumbBottom =
            rowBottom + (m_fRowHeight - thumbSize) * 0.5f;
        CRect thumb(std::fmax(m_RectClient.left + pad,
                              screenWidth * 0.0f),
                    thumbSize + thumbBottom,
                    std::fmax(m_RectClient.left + pad + thumbSize,
                              thumbSize + screenWidth * 0.0f),
                    thumbBottom);

        if (item.m_Sprite.m_pTexture && m_bShowThumbs) {
            if (item.m_bBorder) {
                CSprite2d::DrawRect(
                    thumb,
                    CRGBA(0, 0, 0,
                          Alpha(fade * (item.m_Color.a / 255.0f) *
                                m_Color.a)));
                thumb.left += pad;
                thumb.bottom += pad;
                thumb.right -= pad;
                thumb.top -= pad;
            }
            if (strcasecmp(item.m_szItemName, "CARCOL1") != 0 &&
                strcasecmp(item.m_szItemName, "CARCOL2") != 0) {
                // RGB is tinted by the widget colour only; the
                // edge fade applies to alpha alone (TERAMATI).
                CRGBA const colour(
                    Alpha(item.m_Color.r / 255.0f * m_Color.r),
                    Alpha(item.m_Color.g / 255.0f * m_Color.g),
                    Alpha(item.m_Color.b / 255.0f * m_Color.b),
                    Alpha(fade * (item.m_Color.a / 255.0f) *
                          m_Color.a));
                ext::SpriteDraw(&item.m_Sprite, thumb, colour,
                                item.m_RectUVs.left,
                                item.m_RectUVs.bottom,
                                item.m_RectUVs.right,
                                item.m_RectUVs.bottom,
                                item.m_RectUVs.left,
                                item.m_RectUVs.top,
                                item.m_RectUVs.right,
                                item.m_RectUVs.top);
            } else if (void* ped = ext::FindPlayerPed(0)) {
                void* vehicle =
                    *reinterpret_cast<void**>(
                        static_cast<char*>(ped) + 0x708);
                if (vehicle) {
                    // CARCOL1/CARCOL2 re-checked for the index
                    // byte (TERAMATI).
                    int32 const index =
                        static_cast<uint8*>(vehicle)
                            [strcasecmp(item.m_szItemName,
                                        "CARCOL1") == 0
                                 ? 0x574
                                 : 0x575];
                    ext::RwRGBA const& colour =
                        ext::VehicleColourTable[index];
                    CSprite2d::DrawRect(
                        thumb,
                        CRGBA(colour.r, colour.g, colour.b,
                              Alpha(fade *
                                    (item.m_Color.a / 255.0f) *
                                    m_Color.a)));
                }
            }
        }

        CFont::SetColor(
            CRGBA(255, 255, 255, Alpha(fade * m_Color.a)));
        CFont::SetDropColor(
            CRGBA(0, 0, 0, Alpha(fade * m_Color.a)));
        CFont::SetFontStyle(2);
        m_fTextScale = m_fRowHeight * 0.0225f;
        CFont::SetScale(m_fTextScale);
        ShrinkTextToFit(m_RectClient.top - thumb.right - pad * 4.0f);

        float const textOffset =
            m_bShowThumbs ? thumbSize : thumbSize * 0.5f;
        if (strcasecmp(item.m_szItemPrice, "0") != 0) {
            float const priceGap = ext::FontGetHeight(false) * 0.1f;
            float const nameY = rowBottom + m_fRowHeight * 0.5f -
                                ext::FontGetHeight(false) - priceGap;
            CFont::PrintString(
                pad + (textOffset + thumb.left), nameY,
                ext::TextGet(&ext::TheText, item.m_szItemName));
            ext::RenderFontBuffer();
            CFont::SetColor(CRGBA(0x51, 0x9C, 0x42,
                                  Alpha(fade * m_Color.a)));
            uint16 buffer[256];
            uint16 price[256];
            ext::GxtCharStrcpy(
                buffer, ext::TextGet(&ext::TheText, "DOLLAR"));
            AsciiToGxtChar(item.m_szItemPrice, price);
            ext::GxtCharStrcat(buffer, price);
            CFont::PrintString(pad + (textOffset + thumb.left),
                               rowBottom + m_fRowHeight * 0.5f +
                                   priceGap,
                               buffer);
            // No RenderFontBuffer after the price (TERAMATI).
        } else {
            float const nameY = rowBottom + m_fRowHeight * 0.5f -
                                ext::FontGetHeight(false) * 0.5f;
            CFont::PrintString(
                pad + pad + (textOffset + thumb.left), nameY,
                ext::TextGet(&ext::TheText, item.m_szItemName));
            ext::RenderFontBuffer();
        }
    }

    // Title.
    ext::RenderFontBuffer();
    CRect empty(0.0f, 0.0f, 0.0f, 0.0f);
    SetScissor(empty);
    CFont::SetFontStyle(0);
    CFont::SetColor(CRGBA(255, 255, 255, 255));
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    float const titleX =
        std::fmax(m_RectClient.left + screenWidth / 640.0f * 5.0f,
                  screenWidth * 0.0f);
    m_fTextScale = m_fRowHeight * 0.08f;
    CFont::SetScale(m_fTextScale);
    if (uint16* title = ext::TextGet(&ext::TheText, m_szTitle)) {
        float const width = ext::FontGetStringWidth(title, 1, 0);
        // The -640 divisor is as in the original (TERAMATI).
        float const available = (m_RectClient.top - titleX) +
                                screenWidth / -640.0f * 10.0f;
        if (width > available) {
            m_fTextScale = available / width * m_fTextScale;
            CFont::SetScale(m_fTextScale);
        }
    }
    float const titleY =
        screenHeight * 0.1f + ext::FontGetHeight(false) * -0.5f;
    // The title is looked up a second time and printed even if
    // the lookup returned null (quirk, TERAMATI).
    CFont::PrintString(titleX, titleY,
                       ext::TextGet(&ext::TheText, m_szTitle));
    ext::RenderFontBuffer();
}

// 0x37B854. Quirks (TERAMATI): the OpenFile result is never
// null-checked, sscanf's return value is ignored, the %s fields
// are unbounded, and a line that only sets name/file gets UVs
// (0,0,1,1) — not the Reset() UVs (0,1,1,0).
void CWidgetListShop::LoadFromFile() {
    for (int32 i = 0; i < 800; i++)
        m_FileEntry[i].Reset();

    ext::FileMgrSetDir("data");
    uint64 const file = ext::FileMgrOpenFile("ShopUVs.dat", "r");
    ext::FileMgrSetDir("");

    int32 count = 0;
    while (char* line = ext::FileLoaderLoadLine(file)) {
        if (line[0] == '\0' || std::strchr(line, ';'))
            continue;
        char name[256];
        char fileName[256];
        char border[256];
        std::memset(name, 0, sizeof(name));
        std::memset(fileName, 0, sizeof(fileName));
        std::memset(border, 0, sizeof(border));
        float u1 = 0.0f, v1 = 0.0f, u2 = 1.0f, v2 = 1.0f;
        int32 r = 255, g = 255, b = 255, a = 255;
        std::sscanf(line, "%s %s %f %f %f %f %d %d %d %d %s",
                    name, fileName, &u1, &v1, &u2, &v2, &r, &g,
                    &b, &a, border);

        bool duplicate = false;
        if (count >= 1) {
            for (int32 i = 0; i < count; i++) {
                if (strcasecmp(m_FileEntry[i].m_szItemName,
                               name) == 0) {
                    duplicate = true;
                    break;
                }
            }
        }
        if (duplicate)
            continue;

        m_FileEntry[count] =
            SFileEntry(name, fileName, CRect(u1, v1, u2, v2),
                       CRGBA((uint8)r, (uint8)g, (uint8)b,
                             (uint8)a),
                       strcasecmp(border, "TRUE") == 0);
        count++;
        if (count == 800)
            break;
    }
    ext::FileMgrCloseFile(file);
}

// 0x37BB9C. Quirk: the texture DBs are loaded and unloaded on
// every call, even when no file entry matches (TERAMATI).
void CWidgetListShop::AssignImage(int32 index) {
    ext::LoadAllTextureDBs();
    for (int32 i = 0; i < 800; i++) {
        if (strcasecmp(m_FileEntry[i].m_szItemName,
                       m_ItemData[index].m_szItemName) == 0) {
            m_ItemData[index].m_Sprite.SetTexture(
                m_FileEntry[i].m_szFileName);
            m_ItemData[index].m_RectUVs = m_FileEntry[i].m_RectUVs;
            m_ItemData[index].m_Color = m_FileEntry[i].m_Color;
            m_ItemData[index].m_bBorder = m_FileEntry[i].m_bBorder;
            break;
        }
    }
    ext::UnloadAllTextureDBs();
}

// 0x37BC58. Quirk: adding the "REMCLT" item permanently turns
// thumbnails off for this widget (TERAMATI).
void CWidgetListShop::AddItem(char const* name, char const* price) {
    if (name && strcasecmp("REMCLT", name) == 0)
        m_bShowThumbs = false;
    CWidgetList::AddItem(name, price);
    AssignImage(m_nEntries - 1);
}
