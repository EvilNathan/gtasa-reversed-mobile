// CFont reimplementation from the arm64 disassembly of the locked
// libGTASA.so (SHA-256 12527bfd...). Status: reversed, NOT verified
// on device. Quirks of the original are kept as-is and marked
// "quirk"; uncertain claims are labelled INFERENSI / BELUM TERBUKTI.

#include "Font.h"

#include "../Core/FileLoader.h" // CFileLoader::LoadLine (reversed)
#include "../Core/FileMgr.h"    // CFileMgr (reversed)

#include <cstdio>
#include <cstring>

// ---- external declarations (not yet reversed unless noted) --------

class CTxdStore {
public:
    static int32 AddTxdSlot(char const* name, char const* dbName,
                            bool);                 // 0x6F8A68
    static void LoadTxd(int32 slot, char const* name); // 0x6F8FDC
    static void AddRef(int32 slot);                // 0x6F9068
    static void PushCurrentTxd();                  // 0x6F92A8
    static void SetCurrentTxd(int32 slot, char const* name); // 0x6F91EC
    static void PopCurrentTxd();                   // 0x6F92D4
    static int32 FindTxdSlot(char const* name);    // 0x6F8EA0
    static void RemoveTxdSlot(int32 slot);         // 0x6F8E14
};

class CSprite {
public:
    static void InitSpriteBuffer();  // 0x6EA094
    static void FlushSpriteBuffer(); // 0x6E9FE8
};

class CMessages {
public:
    static int32 GetGxtStringLength(GxtChar* str); // 0x66B0D8
    // return type INFERENSI (only low 16 bits used by CFont)
};

class CHudColours {
public:
    CRGBA GetRGB(uint8 index, uint8 alpha); // 0x51FF28
};
extern CHudColours HudColour; // 0xC20E91

// Free helpers in the original font.cpp TU.
float GetJapaneseWidth(GxtChar ch, bool japanese); // 0x6CB788
void ReadMetFile(char* name, int32 size);          // 0x6CB988
char* GxtCharToAscii(GxtChar* str, uint8);         // 0x66D420
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");  // 0x27D668
// CMenuManager::DrawWindow (reversed, MenuManager.cpp) and
// CTouchInterface::DrawHelpIcon (reversed, TouchInterface.cpp) are
// reached through asm labels so this TU does not pull in those
// headers (they carry their own CRGBA/CRect/CSprite2d copies).
void MenuManagerDrawWindow(void* self, CRect const& rect, char* title,
                           uint8 a, CRGBA colour, uint8 b, uint8 c)
    asm("_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh"); // 0x517E08
void TouchInterfaceDrawHelpIcon(char const* name, float x, float y,
                                float size, int32 alpha)
    asm("_ZN15CTouchInterface12DrawHelpIconEPKcfffi");        // 0x3701F4
extern uint8 FrontEndMenuManagerRaw[]
    asm("FrontEndMenuManager"); // 0xC1DE40, language byte at +0x48

// RsGlobal (0xC9B320): only maximumWidth/maximumHeight are touched.
// Field names INFERENSI, offsets TERAMATI.
struct RsGlobalType {
    void* appName;       // 0x00
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal;

// Japanese metrics globals (font.cpp TU in the original).
extern uint8 IsJapanese;          // 0xCCC5E8
extern int32 numOfPunctIndexes;   // 0xCCC5CC
extern int16 JPNIndexPunct[];     // 0xCCC5D0
extern int32 jCount;              // 0xCE176C
// JMet entries are 0x30 bytes; PrintChar reads 8 floats at +0x08
// and the search in PrintChar compares a GxtChar at +0x04
// (TERAMATI). Full entry layout BELUM TERBUKTI.
extern uint8 JMet[];              // 0xCCC5EC
extern float GLOBAL_FONT_SCALE;   // 0x88EB28, initialised 1.0f
extern uint8 IsInitialized;       // 0xCE1774
extern uint16 foreign_table[];    // 0x88E828
extern char gString[];            // 0xBC0CE8

// CTheScripts intro-text storage (reversed class; raw access here
// to avoid the header, see dedupe note in the report). Entry stride
// 0x44; fields touched: scaleX +0x00, proportional +0x1C, edge byte
// +0x22, fontStyle +0x28 (TERAMATI).
extern uint8 IntroTextLinesRaw[]
    asm("_ZN11CTheScripts14IntroTextLinesE");        // 0x9FB0BC
extern uint16 NumberOfIntroTextLinesThisFrameRaw
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE"); // 0x9FCA3C

// ---- static storage (repo-owned for now, original addr in Font.h) -
CFontSize CFont::Size[2];
CSprite2d CFont::Sprite[3];
CSprite2d CFont::PS2Sprite[15];
CFontDetails CFont::Details;
uint8 CFont::NewLine;
uint8 CFont::PS2Symbol;
CFontRenderState CFont::RenderState;
uint8 CFont::UsingJapaneseLanguage;
uint8 CFont::UsingRussianLanguage;
uint8 CFont::UsingKoreanLanguage;
uint8 CFont::UsingEFIGSLanguage;

namespace {

// fontBuffer (0xCE1778, 0x400 bytes) + pFontBufferPosn (0xCE1B78).
// Records are CFontRenderState headers followed by GxtChar text,
// NUL-terminated and padded to a 4-byte boundary (TERAMATI).
uint8 fontBuffer[0x400];
uint8* pFontBufferPosn = fontBuffer;

bool SpecialLanguage() {
    return (CFont::UsingJapaneseLanguage | CFont::UsingRussianLanguage |
            CFont::UsingKoreanLanguage) != 0;
}

// Alpha-fade applied by SetColor/SetDropColor/ProcessCurrentString:
// if AlphaFade < 255, alpha = (int)(AlphaFade * alpha / 255).
uint8 FadedAlpha(float alphaFade, uint8 alpha) {
    if (alphaFade < 255.0f)
        return static_cast<uint8>(
            static_cast<int32>(alphaFade * alpha / 255.0f));
    return alpha;
}

bool IsPunctChar(GxtChar ch) {
    // Bitmask 0x080042006809 over (ch - 0x21), TERAMATI.
    return ch == 0x21 || ch == 0x24 || ch == 0x2C || ch == 0x2E ||
           ch == 0x2F || ch == 0x3A || ch == 0x3F || ch == 0x4C;
}

bool IsJapanesePunct(GxtChar ch) {
    if (!CFont::UsingJapaneseLanguage || numOfPunctIndexes < 1)
        return false;
    for (int32 i = 0; i < numOfPunctIndexes; i++)
        if (JPNIndexPunct[i] == static_cast<int16>(ch - 0x20))
            return true;
    return false;
}

float HeightForScale(float scaleY) {
    return scaleY * 2.0f + scaleY * 32.0f * 0.5f;
}

} // namespace

// ---- language / texture setup -------------------------------------

void CFont::ClearSpecialLanguages() {
    UsingJapaneseLanguage = 0;
    UsingRussianLanguage = 0;
    UsingKoreanLanguage = 0;
    UsingEFIGSLanguage = 0;
}

void CFont::AddJapaneseTexture() {
    if (!IsInitialized || UsingJapaneseLanguage)
        return;
    UsingJapaneseLanguage = 0; // redundant, kept (quirk)
    UsingRussianLanguage = 0;
    UsingKoreanLanguage = 0;
    UsingEFIGSLanguage = 0;
    AddStandardTexture();
    UsingJapaneseLanguage = 1;
    Sprite[2].SetTexture(const_cast<char*>(
        "Textures\\Fonts\\JapaneseFont.png"));
    ReadMetFile(const_cast<char*>("Textures\\Fonts\\JapaneseFont.met"),
                1024);
}

void CFont::AddRussianTexture() {
    if (IsInitialized && !UsingRussianLanguage) {
        UsingRussianLanguage = 0; // redundant, kept (quirk)
        UsingJapaneseLanguage = 0;
        UsingKoreanLanguage = 0;
        UsingEFIGSLanguage = 0;
        AddStandardTexture();
        ReadMetFile(
            const_cast<char*>("Textures\\Fonts\\RussianFont.met"), 512);
        Sprite[2].SetTexture(const_cast<char*>(
            "Textures\\Fonts\\RussianFont.png"));
    }
    // Set unconditionally, even on the early-out path (quirk).
    UsingRussianLanguage = 1;
}

void CFont::AddEFIGSFont() {
    if (!IsInitialized || UsingEFIGSLanguage)
        return;
    UsingJapaneseLanguage = 0;
    UsingRussianLanguage = 0;
    UsingKoreanLanguage = 0;
    UsingEFIGSLanguage = 1;
    AddStandardTexture();
    Sprite[2].Delete();
}

void CFont::AddStandardTexture() {
    if (Sprite[0].m_pTexture && Sprite[1].m_pTexture)
        return;
    int32 slot = CTxdStore::AddTxdSlot("fonts", "txd", false);
    CTxdStore::LoadTxd(slot, "MODELS/FONTS.TXD");
    CTxdStore::AddRef(slot);
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(slot, nullptr);
    Sprite[0].SetTexture(const_cast<char*>("font2"),
                         const_cast<char*>("font2m"));
    Sprite[1].SetTexture(const_cast<char*>("font1"),
                         const_cast<char*>("font1m"));
    CTxdStore::PopCurrentTxd();
}

void CFont::Shutdown() {
    Sprite[0].Delete();
    Sprite[1].Delete(); // Sprite[2] not deleted (quirk)
    CTxdStore::RemoveTxdSlot(CTxdStore::FindTxdSlot("fonts"));
    // Only PS2Sprite[1..4] are deleted (quirk).
    PS2Sprite[1].Delete();
    PS2Sprite[2].Delete();
    PS2Sprite[3].Delete();
    PS2Sprite[4].Delete();
    CTxdStore::RemoveTxdSlot(CTxdStore::FindTxdSlot("ps2btns"));
}

void CFont::Initialise() {
    ClearSpecialLanguages();
    // FrontEndMenuManager language byte (LANGUAGE enum: 5 Russian,
    // 6 Japanese; everything else, Korean included, takes EFIGS).
    uint8 language = FrontEndMenuManagerRaw[0x48];
    IsInitialized = 1;
    if (language == 5)
        AddRussianTexture();
    else if (language == 6)
        AddJapaneseTexture();
    else
        AddEFIGSFont();
    LoadFontValues();
    SetScale(1.0f);
    SetSlantRefPoint(static_cast<float>(RsGlobal.maximumWidth), 0.0f);
    SetSlant(0.0f);
    SetColor(CRGBA(255, 255, 255, 0));
    SetOrientation(1);
    SetJustify(0);
    SetWrapx(static_cast<float>(RsGlobal.maximumWidth));
    SetCentreSize(static_cast<float>(RsGlobal.maximumWidth));
    SetBackground(0, 0);
    SetBackgroundColor(CRGBA(128, 128, 128, 128));
    SetProportional(1);
    SetFontStyle(0);
    SetRightJustifyWrap(0.0f);
    SetAlphaFade(255.0f);
    SetDropShadowPosition(0);
    int32 slot = CTxdStore::AddTxdSlot("ps2btns", "txd", false);
    CTxdStore::LoadTxd(slot, "MODELS\\PCBTNS.TXD");
    CTxdStore::AddRef(slot);
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(slot, nullptr);
    PS2Sprite[1].SetTexture(const_cast<char*>("up"),
                            const_cast<char*>("upA"));
    PS2Sprite[2].SetTexture(const_cast<char*>("down"),
                            const_cast<char*>("downA"));
    PS2Sprite[3].SetTexture(const_cast<char*>("left"),
                            const_cast<char*>("leftA"));
    PS2Sprite[4].SetTexture(const_cast<char*>("right"),
                            const_cast<char*>("rightA"));
    CTxdStore::PopCurrentTxd();
}

void CFont::LoadFontValues() {
    CFileMgr::SetDir("");
    unsigned long long file =
        CFileMgr::OpenFile("DATA\\FONTS.DAT", "rb");
    int32 fontId = 0;
    char* line = CFileLoader::LoadLine(file);
    while (line) {
        if (line[0] && line[0] != '#') {
            char token[40];
            int32 values[8];
            std::sscanf(line, "%s", token);
            if (!std::strcmp(token, "[TOTAL_FONTS]")) {
                line = CFileLoader::LoadLine(file);
                std::sscanf(line, "%d", &values[0]); // discarded
            } else if (!std::strcmp(token, "[FONT_ID]")) {
                line = CFileLoader::LoadLine(file);
                std::sscanf(line, "%d", &fontId);
            } else if (!std::strcmp(token,
                                     "[REPLACEMENT_SPACE_CHAR]")) {
                line = CFileLoader::LoadLine(file);
                std::sscanf(line, "%d", &values[0]);
                Size[fontId & 0xFF].x[0xD0] =
                    static_cast<uint8>(values[0]);
            } else if (!std::strcmp(token, "[PROP]")) {
                uint16 count = 0;
                do {
                    line = CFileLoader::LoadLine(file);
                    std::sscanf(line, "%d  %d  %d  %d  %d  %d  %d  %d",
                                &values[0], &values[1], &values[2],
                                &values[3], &values[4], &values[5],
                                &values[6], &values[7]);
                    for (int i = 0; i < 8; i++)
                        Size[fontId & 0xFF].x[count + i] =
                            static_cast<uint8>(values[i]);
                    count = static_cast<uint16>(count + 8);
                } while (count < 0xD0);
            } else if (!std::strcmp(token, "[UNPROP]")) {
                line = CFileLoader::LoadLine(file);
                std::sscanf(line, "%d", &values[0]);
                Size[fontId & 0xFF].NonProportionalWidth =
                    static_cast<uint8>(values[0]);
            }
        }
        line = CFileLoader::LoadLine(file);
    }
    CFileMgr::CloseFile(file);
}

void CFont::InitPerFrame() {
    Details.EdgeAmount = 0;
    Details.EdgeSpace = 0;
    Details.DropAmount = 0;
    NewLine = 0;
    PS2Symbol = 0;
    RenderState.Style = -1;
    pFontBufferPosn = fontBuffer;
    CSprite::InitSpriteBuffer();
}

// ---- setters --------------------------------------------------------

void CFont::SetDropShadowPosition(int8 amount) {
    Details.EdgeAmount = 0;
    Details.EdgeSpace = 0;
    Details.DropAmount = amount;
}

void CFont::SetEdge(int8 amount) {
    Details.DropAmount = 0;
    // Japanese caps the edge at 1 (TERAMATI).
    int8 edge = (UsingJapaneseLanguage && amount > 1) ? 1 : amount;
    Details.EdgeAmount = edge;
    Details.EdgeSpace = edge;
}

void CFont::SetColor(CRGBA colour) {
    Details.Color = colour;
    Details.Color.a = FadedAlpha(Details.AlphaFade, colour.a);
}

void CFont::SetDropColor(CRGBA colour) {
    Details.DropColor = colour;
    // Fades by Details.Color.a, not the argument's alpha (quirk).
    Details.DropColor.a = FadedAlpha(Details.AlphaFade, Details.Color.a);
}

void CFont::SetBackgroundColor(CRGBA colour) {
    Details.BGColor = colour;
}

void CFont::SetScale(float scale) {
    Details.ScaleX = scale * 0.54f;
    Details.ScaleY = scale;
}

void CFont::SetSlant(float slant) { Details.Slope = slant; }

void CFont::SetSlantRefPoint(float x, float y) {
    Details.SlopeRefX = x;
    Details.SlopeRefY = y;
}

void CFont::SetWrapx(float wrap) { Details.WrapEnd = wrap; }

void CFont::SetCentreSize(float size) { Details.Centrex = size; }

void CFont::SetRightJustifyWrap(float wrap) {
    Details.RightJustifyWrap = wrap;
}

void CFont::SetAlphaFade(float fade) { Details.AlphaFade = fade; }

void CFont::SetFontStyle(uint8 style) {
    // Mapping tables decoded from the packed-byte shifts in the
    // disassembly (TERAMATI).
    if (SpecialLanguage()) {
        if (static_cast<uint8>(style - 4) < 3) {
            static const uint8 kStyle[3] = {0, 1, 1};
            static const uint8 kExtra[3] = {0, 1, 0};
            Details.Style = kStyle[style - 4];
            Details.ExtraFont = kExtra[style - 4];
        } else {
            Details.Style = 2;
            Details.ExtraFont = 0;
        }
    } else if (static_cast<uint8>(style - 2) < 5) {
        static const uint8 kStyle[5] = {0, 1, 0, 1, 1};
        static const uint8 kExtra[5] = {2, 1, 0, 1, 0};
        Details.Style = kStyle[style - 2];
        Details.ExtraFont = kExtra[style - 2];
    } else {
        Details.Style = style; // passed through unchanged (quirk)
        Details.ExtraFont = 0;
    }
}

void CFont::SetProportional(uint8 on) { Details.Proportional = on; }

void CFont::SetBackground(uint8 on, uint8 outline) {
    Details.Background = on;
    Details.BackgroundOutline = outline;
}

void CFont::SetJustify(uint8 on) { Details.Justify = on; }

void CFont::SetOrientation(uint8 orientation) {
    if (orientation > 2)
        return; // out of range: no change (quirk)
    Details.Centre = orientation == 0;
    Details.RightJustify = orientation == 2;
}

// ---- character mapping ----------------------------------------------

GxtChar CFont::RemapCharacterWithoutGraphic(GxtChar ch) {
    if (ch == 0x91)
        return 0x40;
    return ch > 0x9B ? 0 : ch;
}

GxtChar CFont::FindSubFontCharacter(GxtChar ch, uint8 extraFont) {
    // Note: extraFont == 0 takes the same generic path as 2+ here;
    // the RemapCharacterWithoutGraphic special case lives in the
    // callers (GetCharacterSize / RenderFontBuffer), not here
    // (quirk, TERAMATI).
    if (extraFont == 1) {
        if (ch == 0x1A)
            return ch + 0x80;
        if ((ch & 0xFFFE) == 8)
            return ch + 0x56;
        if (static_cast<uint16>(ch - 1) <= 0x3D) {
            switch (ch) {
            case 1: return 0xD0;
            case 4: return ch + 0x59;
            case 6: return ch + 4; // extraFont == 1, not 2
            case 7: return 0xCE;
            case 14: return 0xCF;
            case 31: return ch + 0x3C;
            case 62: return 0x20; // extraFont == 1
            default: break;       // generic mapping below
            }
        } else if (ch == 0x8F) {
            return 0xCD;
        }
    } else {
        if (ch > 0x3D) {
            if (ch == 0x3E)
                return 0x3E; // extraFont != 1
            if (ch == 0x8F)
                return 0xCD;
        } else if (ch == 6) {
            return extraFont == 2 ? 0xCE : ch + 4;
        } else if (ch == 0x1F) {
            return ch + 0x3C;
        }
    }
    if (static_cast<uint16>(ch - 0x10) <= 9)
        return ch + 0x80;
    if (static_cast<uint16>(ch - 0x21) <= 0x19)
        return ch + 0x7A;
    if (static_cast<uint16>(ch - 0x41) <= 0x19)
        return ch + 0x5A;
    if (static_cast<uint16>(ch - 0x60) <= 0x16)
        return ch + 0x55;
    if (static_cast<uint16>(ch - 0x77) <= 0x15)
        return ch + 0x3E;
    if (static_cast<uint16>(ch - 0x8D) < 2)
        return 0xCC;
    return ch;
}

GxtChar CFont::character_code(uint8 ch) {
    if (static_cast<int8>(ch) < 0)
        return foreign_table[ch - 128];
    return ch;
}

float CFont::GetCharacterSize(GxtChar ch, bool useRenderState) {
    if (Details.Style == 2 && SpecialLanguage()) {
        float width = GetJapaneseWidth(
            static_cast<GxtChar>(ch + 0x20), UsingJapaneseLanguage != 0);
        float scaleX = useRenderState ? RenderState.ScaleX
                                      : Details.ScaleX;
        int8 edge = useRenderState ? RenderState.EdgeAmount
                                   : Details.EdgeAmount;
        return scaleX * (width + edge);
    }
    GxtChar mapped = ch == 0x3F ? 0 : ch;
    GxtChar index = Details.ExtraFont
                        ? FindSubFontCharacter(mapped, Details.ExtraFont)
                        : RemapCharacterWithoutGraphic(mapped);
    uint8 width = Details.Proportional
                      ? Size[Details.Style].x[index]
                      : Size[Details.Style].NonProportionalWidth;
    // useRenderState is ignored in this path (quirk).
    return Details.ScaleX * (width + Details.EdgeAmount);
}

float CFont::GetHeight(bool useRenderState) {
    return HeightForScale(useRenderState ? RenderState.ScaleY
                                         : Details.ScaleY);
}

float CFont::ComputeHeight(float scaleY) {
    return HeightForScale(scaleY);
}

// ---- tokens -----------------------------------------------------------

void CFont::FilterOutTokensFromString(GxtChar* str) {
    // Fixed 256-char stack copy; longer strings overflow it in the
    // original (quirk kept: same buffer size, no bounds check).
    GxtChar copy[256];
    int32 i = 0;
    while (str[i]) {
        copy[i] = str[i];
        i++;
    }
    copy[i] = 0;
    int32 out = 0;
    for (int32 p = 0;; p++) {
        GxtChar ch = copy[p];
        if (ch == '~') {
            // Skip to the closing '~'. An unterminated token reads
            // past the NUL in the original (quirk).
            do {
                ch = copy[++p];
            } while (ch != '~');
            continue;
        }
        if (!ch)
            break;
        str[out++] = ch;
    }
    str[out] = 0;
}

GxtChar* CFont::ParseToken(GxtChar* str, CRGBA& colour, uint8 noColour,
                           char* tokenChar) {
    // str points at the opening '~'. Only single-char tokens
    // (~X~) have an effect; anything else is skipped over.
    if (str[2] == '~') {
        GxtChar token = str[1];
        auto setColour = [&](uint8 index) {
            if (!noColour)
                colour = HudColour.GetRGB(index, colour.a);
            if (tokenChar)
                *tokenChar = static_cast<char>(token);
        };
        switch (token) {
        case '<': PS2Symbol = 3; break;
        case '>': PS2Symbol = 4; break;
        case 'A': case 'a': PS2Symbol = 11; break;
        case 'C': case 'c': PS2Symbol = 14; break;
        case 'D': case 'd': PS2Symbol = 2; break;
        case 'J': case 'j': PS2Symbol = 12; break;
        case 'K': case 'k': PS2Symbol = 9; break;
        case 'M': case 'm': PS2Symbol = 10; break;
        case 'N': case 'n': NewLine = 1; break;
        case 'O': case 'o': PS2Symbol = 6; break;
        case 'Q': case 'q': PS2Symbol = 7; break;
        case 'T': case 't': PS2Symbol = 8; break;
        case 'U': case 'u': PS2Symbol = 1; break;
        case 'V': case 'v': PS2Symbol = 13; break;
        case 'X': case 'x': PS2Symbol = 5; break;
        case 'S': case 's': case 'W': case 'w': setColour(5); break;
        case 'B': case 'b': setColour(2); break;
        case 'F': case 'f': setColour(4); break;
        case 'G': case 'g': setColour(1); break;
        case 'P': case 'p': setColour(8); break;
        case 'R': case 'r': setColour(0); break;
        case 'Y': case 'y': setColour(12); break;
        case 'l': setColour(6); break; // uppercase 'L' does nothing
        case 'H': case 'h':
            if (!noColour) {
                if (colour.r == 255 && colour.g == 255 &&
                    colour.b == 255) {
                    colour = CRGBA(220, 255, 220, colour.a);
                } else {
                    auto brighten = [](uint8 c) {
                        float v = c * 1.5f;
                        return static_cast<uint8>(v < 255.0f ? v
                                                             : 255.0f);
                    };
                    colour = CRGBA(brighten(colour.r),
                                   brighten(colour.g),
                                   brighten(colour.b), colour.a);
                }
            }
            if (tokenChar)
                *tokenChar = static_cast<char>(token);
            break;
        default: break;
        }
    }
    // Skip to just past the closing '~' (reads past the NUL on an
    // unterminated token, quirk).
    GxtChar* p = str + 1;
    while (*p != '~')
        p++;
    return p + 1;
}

GxtChar* CFont::GetNextSpace(GxtChar* str) {
    if (Details.Style == 2 && SpecialLanguage()) {
        if (UsingJapaneseLanguage) {
            IsJapanese = 1;
            if (*str >= 0x80) {
                // Advance while the next char is punctuation that
                // must stay attached to this word.
                for (;;) {
                    str++;
                    GxtChar ch = *str;
                    if (IsPunctChar(ch))
                        continue;
                    if (IsJapanesePunct(ch))
                        continue;
                    return str;
                }
            }
            // fall through to the Japanese ASCII scan below
        } else if (UsingRussianLanguage || UsingKoreanLanguage) {
            IsJapanese = 0;
            if (!*str)
                return str;
            for (;;) {
                if (*str == ' ' || *str == '~')
                    return str;
                str++;
                if (!*str)
                    return str;
            }
        } else {
            // Unreachable through SpecialLanguage() (quirk path kept
            // for fidelity): scan for a non-ASCII char.
            if (*str) {
                GxtChar* p = str;
                while (*p <= 0x7F) {
                    p++;
                    if (!*p)
                        goto notJapanese;
                }
                IsJapanese = 1;
                // Original restarts the Japanese scan at str
                // (x0 unchanged), not at p (TERAMATI 0x6CECCC).
                goto japaneseAsciiScan;
            }
        notJapanese:
            IsJapanese = 0;
            if (!*str)
                return str;
            for (;;) {
                if (*str == ' ' || *str == '~')
                    return str;
                str++;
                if (!*str)
                    return str;
            }
        }
    }
    // Plain path (TERAMATI 0x6CEDC8, Style != 2 or no special
    // language): stop at NUL, ' ' or '~'; tokens are NOT skipped
    // and chars > 0x7F do not stop the scan. (Wave-2 A/B:
    // "~r~abc def" returns offset 0, not 6.)
    for (;;) {
        GxtChar ch = *str;
        if (ch == 0 || ch == ' ' || ch == '~')
            return str;
        str++;
    }
japaneseAsciiScan:
    // Japanese ASCII fallthrough (TERAMATI 0x6CED58): a token at
    // the current position (start, or right after a skipped
    // token) is skipped whole; once a normal char is consumed,
    // '~' stops the scan like ' ', NUL and chars > 0x7F.
    for (;;) {
        GxtChar ch = *str;
        if (ch == '~') {
            str++; // past the opening '~'
            GxtChar tc;
            do {
                tc = *str++;
            } while (tc != '~'); // ends past the closing '~'
            continue;
        }
        for (;;) {
            if (ch == 0 || ch == ' ' || ch > 0x7F || ch == '~')
                return str;
            ch = *++str;
        }
    }
}

// ---- measuring --------------------------------------------------------

namespace {

// Shared word-measure loop of the Japanese GetStringWidth path and
// the 3-bool overload: measure until GetNextSpace's end, or to the
// end of the string when wholeString is set, skipping ~tokens~.
float MeasureWord(GxtChar* str, uint8 wholeString) {
    GxtChar* end = CFont::GetNextSpace(str);
    float width = 0.0f;
    GxtChar* p = str;
    for (;;) {
        GxtChar ch;
        if (p >= end) {
            if (!wholeString || !*p)
                break;
            ch = *p;
            if (ch != '~')
                goto measure;
        } else {
            ch = *p;
            if (ch != '~')
                goto measure;
        }
        // Skip a ~token~ (unterminated reads past the NUL, quirk).
        p++;
        do {
            ch = *p++;
        } while (ch != '~');
        ch = *p;
        if (ch == 0 || ch == '~')
            continue;
    measure:
        if (ch == 0 || ch == '~')
            continue;
        width += CFont::GetCharacterSize(
            static_cast<GxtChar>(ch - 0x20), false);
        p++;
    }
    return width;
}

} // namespace

float CFont::GetStringWidth(GxtChar* str, uint8 wholeString, uint8,
                            uint8) {
    return MeasureWord(str, wholeString);
}

float CFont::GetStringWidth(GxtChar* str, uint8 wholeString,
                            uint8 introText) {
    if (Details.Style == 2 && SpecialLanguage()) {
        if (UsingJapaneseLanguage) {
            IsJapanese = 1;
            return MeasureWord(str, wholeString);
        }
        if (UsingRussianLanguage || UsingKoreanLanguage) {
            IsJapanese = 0;
        } else {
            // Unreachable quirk path, as in GetNextSpace.
            if (*str) {
                GxtChar* p = str;
                while (*p <= 0x7F) {
                    p++;
                    if (!*p)
                        goto measureCopy;
                }
                IsJapanese = 1;
                return MeasureWord(str, wholeString);
            }
        measureCopy:
            IsJapanese = 0;
        }
    }
    // Copy at most 0x190 chars into a stack buffer.
    int32 length = CMessages::GetGxtStringLength(str) & 0xFFFF;
    int32 count = length > 0x190 ? 0x190 : length;
    GxtChar copy[0x191];
    if (count) {
        std::memcpy(copy, str, count * 2 + 2);
        copy[count] = 0;
    } else {
        copy[0] = 0;
    }
    uint8* intro = IntroTextLinesRaw +
                   NumberOfIntroTextLinesThisFrameRaw * 0x44;
    float width = 0.0f;
    GxtChar* p = copy;
    uint8 seenChar = 0;  // w8 in the original
    uint8 afterToken = 0; // w22 in the original
    for (;;) {
        GxtChar ch = *p;
        if (!ch)
            break;
        if (!wholeString && ch == ' ')
            break;
        if (ch == '~') {
            if (!wholeString && (seenChar | afterToken))
                break;
            p++;
            if (*p == 'm') {
                width += Details.ScaleY * 20.0f;
                seenChar = 1;
            }
            while (*p != '~')
                p++;
            p++;
            if (seenChar) {
                afterToken = 1;
                continue;
            }
            ch = *p;
            seenChar = 0;
            if (ch == '~') {
                afterToken = 1;
                continue;
            }
            if (!ch)
                break;
            if (!wholeString && ch == ' ')
                break;
            // fall through and measure ch
        } else if (afterToken && ch == ' ' && !wholeString) {
            break;
        }
        if (!introText) {
            width += GetCharacterSize(
                static_cast<GxtChar>(ch - 0x20), false);
        } else {
            // Measure with the current intro-text line's settings
            // (inlined GetCharacterSize variant, TERAMATI).
            GxtChar mapped = static_cast<GxtChar>(ch - 0x20);
            if (mapped == 0x3F)
                mapped = 0;
            int32 style = *reinterpret_cast<int32*>(intro + 0x28);
            uint8 proportional = intro[0x1C];
            int8 edge = static_cast<int8>(intro[0x22]);
            float scaleX = *reinterpret_cast<float*>(intro);
            GxtChar index;
            int32 sizeIndex;
            if (style == 3) {
                index = FindSubFontCharacter(mapped, 1);
                sizeIndex = 1;
            } else if (style == 2) {
                index = FindSubFontCharacter(mapped, 2);
                sizeIndex = 0;
            } else {
                index = RemapCharacterWithoutGraphic(mapped);
                sizeIndex = style & 0xFF;
            }
            uint8 charWidth =
                proportional ? Size[sizeIndex].x[index]
                             : Size[sizeIndex].NonProportionalWidth;
            width += scaleX * (charWidth + edge);
        }
        p++;
        seenChar = 1;
    }
    return width;
}


void CFont::GetTextRect(CRect* rect, float x, float y, GxtChar* str) {
    int16 lines = ProcessCurrentString(0, x, y, str);
    if (Details.Centre) {
        rect->left = x - (Details.Centrex * 0.5f + 4.0f);
        rect->right = x + (Details.Centrex * 0.5f + 4.0f);
    } else if (Details.RightJustify) {
        rect->left = Details.RightJustifyWrap - 4.0f;
        rect->right = x + 4.0f;
    } else {
        rect->left = x - 4.0f;
        rect->right = Details.WrapEnd + 4.0f;
    }
    rect->top = y - 4.0f;
    // Line count is taken as uint8 here (quirk).
    rect->bottom = y + HeightForScale(Details.ScaleY) *
                           static_cast<uint8>(lines) +
                   4.0f;
}

void CFont::PrintString(float x, float y, GxtChar* str) {
    if (!*str || *str == '*')
        return;
    if (Details.Background) {
        // RenderState.Colour rgb is seeded from Details.Color; its
        // alpha is left untouched (quirk).
        RenderState.Colour.r = Details.Color.r;
        RenderState.Colour.g = Details.Color.g;
        RenderState.Colour.b = Details.Color.b;
        int16 lines = ProcessCurrentString(0, x, y, str);
        CRect rect;
        if (Details.Centre) {
            rect.left = x - (Details.Centrex * 0.5f + 4.0f);
            rect.right = x + (Details.Centrex * 0.5f + 4.0f);
        } else if (Details.RightJustify) {
            rect.left = Details.RightJustifyWrap - 4.0f;
            rect.right = x + 4.0f;
        } else {
            rect.left = x - 4.0f;
            rect.right = Details.WrapEnd + 4.0f;
        }
        rect.top = y - 4.0f;
        rect.bottom = y + HeightForScale(Details.ScaleY) *
                              static_cast<uint8>(lines) +
                      4.0f;
        if (Details.BackgroundOutline) {
            rect.left -= 1.0f;
            rect.top -= 1.0f;
            rect.right += 1.0f;
            rect.bottom += 1.0f;
            MenuManagerDrawWindow(FrontEndMenuManagerRaw, rect, nullptr,
                                  0, Details.BGColor, 0, 1);
        } else {
            CSprite2d::DrawRect(rect, Details.BGColor);
        }
        Details.Background = 0;
    }
    ProcessCurrentString(1, x, y, str);
}

void CFont::PrintStringFromBottom(float x, float y, GxtChar* str) {
    int16 lines = ProcessCurrentString(0, x, y, str);
    float newY = y - lines * HeightForScale(Details.ScaleY);
    if (Details.Slope != 0.0f)
        newY -= Details.Slope * (Details.SlopeRefX - x) +
                Details.SlopeRefY;
    PrintString(x, newY, str);
}

int16 CFont::GetNumberLines(float x, float y, GxtChar* str) {
    return ProcessCurrentString(0, x, y, str);
}

void CFont::ProcessStringToDisplay(float x, float y, GxtChar* str) {
    ProcessCurrentString(1, x, y, str);
}

// ---- layout -----------------------------------------------------------

int16 CFont::ProcessCurrentString(uint8 display, float x, float y,
                                  GxtChar* str) {
    float lineWidthSoFar = (Details.Centre | Details.RightJustify)
                               ? x
                               : 0.0f; // s15
    CRGBA colourSaved = Details.Color;
    char tokenChar = 0;
    if (Details.Style == 2 && SpecialLanguage()) {
        if (UsingJapaneseLanguage) {
            IsJapanese = 1;
        } else if (UsingRussianLanguage || UsingKoreanLanguage) {
            IsJapanese = 0;
        } else {
            // Unreachable quirk path, as in GetNextSpace.
            IsJapanese = 0;
            for (GxtChar* p = str; *p; p++) {
                if (*p > 0x7F) {
                    IsJapanese = 1;
                    break;
                }
            }
        }
    }
    int16 lines = 0;
    if (!*str)
        goto done;
    {
        GxtChar* lineStart = str;
        GxtChar* p = str;
        uint8 firstWord = 1;
        int16 spaces = 0;
        float lineWidth = 0.0f; // s11
        GxtChar buffer[0x190];
        for (;;) {
            PS2Symbol = 0;
            float wordWidth = GetStringWidth(p, 0, 0);
            if (*p == '~') {
                CRGBA dummy;
                p = ParseToken(p, dummy, 1, &tokenChar);
            }
            float wrapLimit = Details.Centre
                                  ? Details.Centrex
                                  : Details.RightJustify
                                        ? x - Details.RightJustifyWrap
                                        : Details.WrapEnd;
            float total = lineWidthSoFar + wordWidth;
            bool accept = firstWord || total <= wrapLimit;
            if (!accept) {
                GxtChar ch = *p;
                if (IsPunctChar(ch) || IsJapanesePunct(ch))
                    accept = true;
            }
            if (accept && !NewLine) {
                p = GetNextSpace(p);
                GxtChar ch = *p;
                if (!ch) {
                    float renderX = Details.Centre
                                        ? x - total * 0.5f
                                        : Details.RightJustify
                                              ? x - total
                                              : x;
                    lines++;
                    if (display)
                        RenderString(renderX, y, lineStart, p, 0.0f);
                    lineWidthSoFar = total;
                    break;
                }
                if (!firstWord) {
                    if (!UsingJapaneseLanguage || !IsJapanese ||
                        ch == ' ')
                        spaces++;
                }
                if (ch == '~' ||
                    (UsingJapaneseLanguage && IsJapanese &&
                     ch != ' ')) {
                    lineWidth = total;
                    firstWord = 0;
                } else {
                    lineWidth = total + GetCharacterSize(
                                            static_cast<GxtChar>(
                                                ch - 0x20),
                                            false);
                    firstWord = 0;
                    if (ch == ' ')
                        p++;
                    lineWidthSoFar = lineWidth;
                }
                if (PS2Symbol)
                    PS2Symbol = 0;
                if (!*p)
                    break;
                continue;
            }
            // Break the line here.
            GxtChar* endPtr = PS2Symbol ? p - 3 : p;
            GxtChar* renderEnd = NewLine ? endPtr - 3 : endPtr;
            float justifySpace = 0.0f;
            if (Details.Justify && !Details.Centre)
                justifySpace =
                    (Details.WrapEnd - lineWidth) / spaces;
            float renderX;
            if (Details.Centre)
                renderX = x - lineWidthSoFar * 0.5f;
            else if (Details.RightJustify)
                renderX = x - (lineWidthSoFar -
                               GetCharacterSize(0, false));
            else
                renderX = x;
            if (display)
                RenderString(renderX, y, lineStart, renderEnd,
                             justifySpace);
            lines++;
            if (tokenChar) {
                std::sprintf(gString, "~%c~", tokenChar);
                GxtChar* nextStart = NewLine ? renderEnd + 3
                                             : renderEnd;
                if (nextStart < buffer ||
                    nextStart >= buffer + 0x190) {
                    // Rebuild the remaining string in the stack
                    // buffer, prefixed with the colour token so it
                    // carries over to the next line.
                    int32 i = 0;
                    while (gString[i]) {
                        buffer[i] = static_cast<uint8>(gString[i]);
                        i++;
                    }
                    int32 j = 0;
                    while (nextStart[j]) {
                        buffer[i + j] = nextStart[j];
                        j++;
                    }
                    buffer[i + j] = 0;
                    lineStart = buffer;
                } else {
                    // Already in the buffer: write the token into
                    // the 3 chars before the remaining string.
                    lineStart = nextStart - 3;
                    for (int32 i = 0; i < 3; i++)
                        lineStart[i] =
                            static_cast<uint8>(gString[i]);
                }
                tokenChar = 0;
            } else {
                lineStart = endPtr;
            }
            y += HeightForScale(Details.ScaleY);
            lineWidthSoFar = (Details.Centre | Details.RightJustify)
                                 ? x
                                 : 0.0f;
            lineWidth = 0.0f;
            spaces = 0;
            NewLine = 0;
            firstWord = 1;
            p = lineStart;
            if (PS2Symbol)
                PS2Symbol = 0;
            if (!*p)
                break;
        }
    }
done:
    if (display) {
        Details.Color = colourSaved;
        Details.Color.a = FadedAlpha(Details.AlphaFade, colourSaved.a);
    }
    return lines;
}

// ---- rendering ----------------------------------------------------------

void CFont::RenderString(float x, float y, GxtChar* start, GxtChar* end,
                         float justifySpace) {
    if (RenderState.Style != Details.Style) {
        RenderFontBuffer();
        RenderState.Style = Details.Style;
    }
    CRGBA colourSaved = Details.Color;
    float dropScaleX = RsGlobal.maximumWidth / 640.0f;
    float dropScaleY = RsGlobal.maximumHeight / 448.0f;
    if (Details.DropAmount) {
        int8 drop = Details.DropAmount;
        Details.Shadow = 1;
        Details.Color = Details.DropColor;
        Details.DropAmount = 0;
        if (Details.Slope != 0.0f) {
            Details.SlopeRefX += dropScaleX * drop;
            Details.SlopeRefY += dropScaleY * drop;
        }
        RenderString(x + dropScaleX * drop, y + dropScaleY * drop,
                     start, end, justifySpace);
        Details.Color = colourSaved;
        Details.DropAmount = drop;
        Details.Shadow = 0;
    } else if (Details.EdgeAmount) {
        int8 edge = Details.EdgeAmount;
        Details.Shadow = 1;
        Details.Color = Details.DropColor;
        Details.EdgeAmount = 0;
        if (Details.Slope != 0.0f) {
            Details.SlopeRefX += dropScaleX * edge;
            Details.SlopeRefY += dropScaleY * edge;
        }
        float dx = dropScaleX * edge;
        float dy = dropScaleY * edge;
        RenderString(x + dx, y - dy, start, end, justifySpace);
        RenderString(x - dx, y - dy, start, end, justifySpace);
        RenderString(x + dx, y + dy, start, end, justifySpace);
        RenderString(x - dx, y + dy, start, end, justifySpace);
        RenderString(x + dx, y, start, end, justifySpace);
        RenderString(x - dx, y, start, end, justifySpace);
        RenderString(x, y + dy, start, end, justifySpace);
        RenderString(x, y - dy, start, end, justifySpace);
        Details.Color = colourSaved;
        Details.EdgeAmount = edge;
        Details.Shadow = 0;
    }
    // Flush first if this record would not fit (0x34 bytes of
    // headroom beyond the text, TERAMATI).
    if (pFontBufferPosn >=
        fontBuffer + 0x400 - 0x34 - (end - start) * 2) {
        RenderFontBuffer();
    }
    CFontRenderState* header =
        reinterpret_cast<CFontRenderState*>(pFontBufferPosn);
    // header->id is never written (quirk).
    header->x = x;
    header->y = y;
    header->ScaleX = Details.ScaleX;
    header->ScaleY = Details.ScaleY;
    header->Colour = Details.Color;
    header->PixelsToAdd = justifySpace;
    header->Slope = Details.Slope;
    header->SlopeRefX = Details.SlopeRefX;
    header->SlopeRefY = Details.SlopeRefY;
    header->Shadow = Details.Shadow;
    header->ExtraFont = Details.ExtraFont;
    header->Proportional = Details.Proportional;
    header->Style = Details.Style;
    header->EdgeAmount = Details.EdgeSpace;
    pFontBufferPosn += sizeof(CFontRenderState);
    GxtChar* p = start;
    while (p < end) {
        if (*p == '~') {
            CRGBA colour = Details.Color;
            GxtChar* next =
                ParseToken(p, colour, RenderState.Shadow, nullptr);
            if (!Details.Shadow && !PS2Symbol) {
                Details.Color.r = colour.r;
                Details.Color.g = colour.g;
                Details.Color.b = colour.b;
                // Alpha deliberately not copied (quirk).
            }
            PS2Symbol = 0;
            if (p != next) {
                int32 count = static_cast<int32>(next - p);
                std::memcpy(pFontBufferPosn, p, count * 2);
                pFontBufferPosn += count * 2;
                p = next;
            }
        } else {
            *reinterpret_cast<GxtChar*>(pFontBufferPosn) = *p;
            pFontBufferPosn += 2;
            p++;
        }
    }
    *reinterpret_cast<GxtChar*>(pFontBufferPosn) = 0;
    pFontBufferPosn += 2;
    // Pad to a 4-byte boundary.
    while (reinterpret_cast<uintptr_t>(pFontBufferPosn) & 3)
        pFontBufferPosn += 2;
    if (!Details.Shadow)
        Details.Color = colourSaved;
}

void CFont::PrintChar(float x, float y, GxtChar ch) {
    // Culling (TERAMATI): note the 14*ScaleY top margin, which is
    // not GetHeight's 18*ScaleY.
    if (RenderState.ScaleY * 32.0f * 0.5f - RenderState.ScaleY * 2.0f >
        y)
        return;
    if (RsGlobal.maximumHeight < y)
        return;
    if (-GetCharacterSize(ch, true) > x)
        return;
    if (RsGlobal.maximumWidth < x)
        return;
    if (PS2Symbol)
        return;
    bool isSpace = false;
    if (ch == 0x3F || ch == 0) {
        ch = 0;
        isSpace = true;
    }
    int16 style = RenderState.Style;
    float width; // s4: glyph width in 1/32 units
    if (style == 2 && SpecialLanguage()) {
        width = GetJapaneseWidth(static_cast<GxtChar>(ch + 0x20),
                                 UsingJapaneseLanguage != 0) *
                0.03125f;
    } else {
        uint8 charWidth =
            RenderState.Proportional == 1
                ? Size[style].x[ch]
                : Size[style].NonProportionalWidth;
        width = charWidth * 0.03125f;
    }
    float top = y + RenderState.ScaleY * 32.0f * 0.5f;
    if (style == 2 &&
        (UsingRussianLanguage || UsingKoreanLanguage ||
         (UsingJapaneseLanguage && IsJapanese))) {
        // Japanese/Russian/Korean glyph from the .met table.
        int32 index;
        if (!(UsingJapaneseLanguage | UsingRussianLanguage |
              UsingKoreanLanguage)) {
            // Unreachable quirk path: linear search of JMet.
            index = 0x1F;
            for (int32 i = 0; i < jCount; i++) {
                uint16 code = *reinterpret_cast<uint16*>(
                    JMet + i * 0x30 + 4);
                if (code == static_cast<uint16>(ch + 0x20)) {
                    index = i;
                    break;
                }
            }
        } else if (static_cast<uint16>(ch + 0x20 + 0x7F4C) <= 2) {
            index = ch + 0x20 + jCount - 0x80B7;
        } else if ((ch + 0x20) & 0x8000) {
            index = (ch + 0x20) & 0x7FFF;
        } else {
            index = jCount + 0x20 > ch + 0x20 ? ch : 0x20;
        }
        float* uv = reinterpret_cast<float*>(JMet + index * 0x30 + 8);
        CRect rect(x, top,
                   x + GLOBAL_FONT_SCALE * width *
                           (RenderState.ScaleX * 32.0f),
                   y);
        CSprite2d::AddToBuffer(rect, RenderState.Colour, uv[0], uv[1],
                               uv[2], uv[3], uv[4], uv[5], uv[6],
                               uv[7]);
        return;
    }
    GxtChar index =
        (RenderState.ExtraFont == 1 && ch == 0xD0) ? 0 : ch;
    float u = (index & 0xF) * 0.0625f;
    float right = x + width * (RenderState.ScaleX * 32.0f);
    if (style > 2) {
        if (isSpace)
            return;
        float v = ((index >> 4) & 0xFFF) * 0.0625f;
        float u2 = u + width * 0.0625f;
        CRect rect(x, top, right, y);
        // Float arguments transcribed exactly as the original
        // computes them, including the ones that reuse rect/width
        // values (TERAMATI register values; semantics of the last
        // four BELUM TERBUKTI).
        CSprite2d::AddToBuffer(rect, RenderState.Colour, u, v, u2,
                               right, width, v + 0.0625f,
                               u2 - 0.0001f, v + 0.0625f - 0.0001f);
        return;
    }
    float v = ((index >> 4) & 0xFFF) / 12.8f;
    float u2 = u + 0.0625f;
    if (isSpace)
        return;
    right = x + RenderState.ScaleX * 32.0f;
    if (RenderState.Slope == 0.0f && index >= 0xC0) {
        CRect rect(x, top, right, y);
        CSprite2d::AddToBuffer(rect, RenderState.Colour, u,
                               v + 0.0021f, u2 - 0.001f, v + 0.078125f,
                               u2, v + 0.062125f, -0.001f,
                               v + 0.063125f);
    } else if (RenderState.Slope != 0.0f) {
        CRect rect(x, y + 0.015f + RenderState.ScaleY * 40.0f * 0.5f,
                   right, y + 0.015f);
        CSprite2d::AddToBuffer(rect, RenderState.Colour, u,
                               v + 0.00055f, u2 - 0.001f,
                               v + 0.088125f, v + 0.076025f,
                               v + 0.069125f, v + 0.0021f,
                               v + 0.086025f);
    } else {
        CRect rect(x, y + RenderState.ScaleY * 40.0f * 0.5f, right,
                   y);
        CSprite2d::AddToBuffer(rect, RenderState.Colour, u,
                               v + 0.0021f, u2 - 0.001f, v + 0.078125f,
                               v + 0.076025f, v + 0.069125f,
                               RenderState.ScaleY * 40.0f, 0.078125f);
    }
}

void CFont::RenderFontBuffer() {
    if (pFontBufferPosn == fontBuffer)
        return;
    Sprite[RenderState.Style].SetRenderState();
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    uint8* record = fontBuffer;
    std::memcpy(static_cast<void*>(&RenderState), record, sizeof(CFontRenderState));
    CRGBA colour = RenderState.Colour;
    float x = RenderState.x;
    float y = RenderState.y;
    GxtChar* p = reinterpret_cast<GxtChar*>(record +
                                            sizeof(CFontRenderState));
    while (reinterpret_cast<uint8*>(p) < pFontBufferPosn) {
        PS2Symbol = 0;
        uint8 ps2Flag = 0;
        if (*p == '~') {
            if (p[1] == 'm') {
                // ~m~ help-icon token at the start of a token run.
                char* name = GxtCharToAscii(p, 0);
                float size = HeightForScale(RenderState.ScaleY);
                TouchInterfaceDrawHelpIcon(name, x, y, size,
                                           RenderState.Colour.a);
                x += size;
            }
            while (*p == '~' && !PS2Symbol) {
                p = ParseToken(p, colour, RenderState.Shadow, nullptr);
                if (!RenderState.Shadow)
                    RenderState.Colour = colour;
                if (*p == '~' && p[1] == 'm' && !PS2Symbol) {
                    PS2Symbol = 10;
                    if (!RenderState.Shadow)
                        RenderState.Colour = colour;
                    break;
                }
            }
            ps2Flag = PS2Symbol;
        }
        GxtChar ch = *p;
        if (ch != 0 && static_cast<uint16>(ch - 1) > 0x1E) {
            GxtChar index;
            if (RenderState.Style == 2 && SpecialLanguage()) {
                index = static_cast<GxtChar>(ch - 0x20);
            } else if (RenderState.ExtraFont) {
                index = FindSubFontCharacter(
                    static_cast<GxtChar>(ch - 0x20),
                    RenderState.ExtraFont);
            } else {
                index = RemapCharacterWithoutGraphic(
                    static_cast<GxtChar>(ch - 0x20));
            }
            if (RenderState.Slope != 0.0f) {
                y = RenderState.Slope * (RenderState.SlopeRefX - x) +
                    RenderState.SlopeRefY;
            }
            if (!(ps2Flag && RenderState.Shadow))
                PrintChar(x, y, index);
            if (!PS2Symbol) {
                float charWidth;
                if (RenderState.Style == 2 && SpecialLanguage()) {
                    charWidth = GetJapaneseWidth(
                        static_cast<GxtChar>(index + 0x20),
                        UsingJapaneseLanguage != 0);
                } else if (RenderState.Proportional == 1) {
                    charWidth =
                        Size[RenderState.Style]
                            .x[index == 0x3F ? 0 : index];
                } else {
                    charWidth =
                        Size[RenderState.Style].NonProportionalWidth;
                }
                x += RenderState.ScaleX *
                     (charWidth + RenderState.EdgeAmount);
            }
            if (index != 0)
                x += RenderState.PixelsToAdd;
            // Advance unless this is the terminating NUL with no
            // PS2 symbol pending (TERAMATI).
            if (ps2Flag || ch != 0)
                p++;
            if (ps2Flag) {
                PS2Symbol = 0;
                Sprite[RenderState.Style].SetRenderState();
            }
            continue;
        }
        if (ch != 0) {
            // Control chars 1..0x1F are skipped.
            p++;
            continue;
        }
        // End of this record: step over the NUL + padding to the
        // next header.
        uint8* next = reinterpret_cast<uint8*>(p) + 2;
        while (reinterpret_cast<uintptr_t>(next) & 3)
            next += 2;
        if (next >= pFontBufferPosn)
            break;
        record = next;
        std::memcpy(static_cast<void*>(&RenderState), record, sizeof(CFontRenderState));
        colour = RenderState.Colour;
        x = RenderState.x;
        y = RenderState.y;
        p = reinterpret_cast<GxtChar*>(record +
                                       sizeof(CFontRenderState));
    }
    CSprite::FlushSpriteBuffer();
    CSprite2d::RenderVertexBuffer();
    pFontBufferPosn = fontBuffer;
}
