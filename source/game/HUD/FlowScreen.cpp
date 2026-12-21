// FlowScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 4062). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor leaves statsStart/briefsEnd/totalOffset/
//   timeClicked/lastMouseCoords uninitialised; when a game is
//   playing (and sign-out was not initialised) presentsTex
//   and both char textures stay null and hasBriefs comes from
//   CMessages::PreviousBriefs[0].pMessage, otherwise the char
//   textures are two distinct random "menu_main<1..4>" picks.
// - Update: activating an item or going back returns early,
//   skipping MenuScreen::Update, the char-texture countdown
//   and TextureDatabaseRuntime::UpdateStreaming. The
//   countdown runs when NOT playing or sign-out-initialised
//   (the inverse of the ctor/Render panel condition).
// - Render's panel alpha cap is loop-carried: curAlpha is
//   clamped to the previous piece's newAlpha (initialised to
//   pieceAlphas[0][0]'s value), so at charCountdown >= 0.5
//   only the first curChar piece is visible. The exact
//   source form is BELUM TERBUKTI; the register behaviour is
//   reproduced as observed.
// - The item quad's second feathered quad has
//   coords[1].y = leftY + 1.7 + upperDir.y * 1.7 * -700
//   (circleCenter.y where the x term uses * 2), as observed.
// - The map quad sets statsStart = 320 - 240 * (w / h) and
//   briefsEnd = 320 + 240 * (w / h) (left/right edges;
//   batch62 koreksi: disasm lib lokal 0x359388 stp s1,s0,
//   [x19,#64] dua register beda, dan byte briefsEnd orig
//   _ar 0xaa = 746.6666f persis 320+240*(1920/1080),
//   statsStart 0x54 = -106.6667f; bentuk lama
//   statsStart == briefsEnd salah), its colour alpha byte
//   is (uint8)(opacity * screen
//   width), and maVertices[1].t is left stale. It is filled
//   directly instead of via DrawQuad to keep all three.
// - DrawFeatheredQuad divides alpha by 3 in place, draws a
//   copy of pos, then shifts the caller's pos and draws it
//   again, so DrawQuad's in-place alpha scaling and screen
//   transform apply twice to colours and once (second draw)
//   to the caller's pos.
#include "FlowScreen.h"

#include <cmath>
#include <cstdlib>
#include <new>

// gMobileMenu fields this TU touches (offsets TERAMATI; the
// canonical MobileMenu definition is in MobileMenu.h, which
// cannot be included here — see header note).
struct RawMobileMenu {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;    // 0x20
    uint32 stackNumEntries;    // 0x24
    MenuScreen** stackData;    // 0x28
    MenuScreen* pendingScreen; // 0x30
    uint8 pad38[0x75 - 0x38];
    bool initializedForSignOut; // 0x75
    uint8 pad76[0x8E - 0x76];
    bool pointerMode;           // 0x8E
    uint8 pad8F[0x90 - 0x8F];
    CVector2D pointerCoords[4]; // 0x90
    int32 pointerState[4];      // 0xB0
};

namespace {

extern "C" {
bool MenuIsPlayingGame(bool a) asm("_Z18Menu_IsPlayingGameb");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
bool LeftPressed() asm("_Z11LeftPressedv");
bool RightPressed() asm("_Z12RightPressedv");
bool BackPressed() asm("_Z11BackPressedv");
int32 OSTimeMS() asm("_Z9OS_TimeMSv");
int32 OSScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
void RwTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
RwTexture** CHIDGetHelpSprite(const char* name, int32 mapping,
                              CVector2D* uvA, CVector2D* uvB)
    asm("_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void TextureDatabaseUpdateStreaming(float dt, bool a)
    asm("_ZN22TextureDatabaseRuntime15UpdateStreamingEfb");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop, bool keep)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
uint16* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
void CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
float CFontGetHeight(bool a) asm("_ZN5CFont9GetHeightEb");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwIm2DRenderPrimitiveBugfix(int32 type, RwOpenGLVertex* verts,
                                 int32 count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi");
void StatsScreenCtor(void* self) asm("_ZN11StatsScreenC2Ev");
void BriefScreenCtor(void* self) asm("_ZN11BriefScreenC2Ev");
} // extern "C"

} // namespace

extern RawMobileMenu gMobileMenuRaw asm("gMobileMenu");
extern uint8 rsGlobalRaw[] asm("RsGlobal"); // width +8, height +0xC
extern RwOpenGLVertex maVertices[] asm("maVertices");
extern uint8 theTextRaw[] asm("TheText");
extern uint8 audioEngineRaw[] asm("AudioEngine");
extern uint8 previousBriefsRaw[]
    asm("_ZN9CMessages14PreviousBriefsE");
extern int32 lastDevice asm("lastDevice");
extern float mapModeOpacity asm("mapModeOpacity");

namespace {

// DestroyTexture(RwTexture*&) inline (MobileMenu.cpp:702).
void DestroyTexture(RwTexture*& tex) {
    if (tex) {
        RwTextureDestroy(tex);
        tex = nullptr;
    }
}

// GetTexture wrapper (696-697): fetch + refCount++.
RwTexture* GetTextureRef(const char* name) {
    RwTexture* tex = FlowScreenGetTexture(name);
    tex->refCount++;
    return tex;
}

// PlayErrorSound/PlaySelectSound/PlayBackSound/PlayNavSound
// inlines: events 4/1/2/3, suppressed for Amazon downloads.
void PlaySound(int32 event) {
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, event,
                                             0.0f, 1.0f);
}

// Clamp(float, float, float) inline (709): fminnm + fcsel lt.
float Clamp(float v, float lo, float hi) {
    float m = std::fmin(v, hi);
    return v < lo ? lo : m;
}

int32 ScreenWidthInt() {
    return *reinterpret_cast<int32*>(rsGlobalRaw + 8);
}
float ScreenWidth() { return static_cast<float>(ScreenWidthInt()); }
float ScreenHeight() {
    return static_cast<float>(
        *reinterpret_cast<int32*>(rsGlobalRaw + 0xC));
}

// ScreenToMenu x component (997) for a screen x.
float ScreenToMenuX(float screenX) {
    float w = ScreenWidth();
    return (screenX * 480.0f + w * -240.0f) / ScreenHeight() +
           320.0f;
}

// GetTitleSafeFontTop inline (993-997), recomputed identically
// when below 438, clamped to 438 above it (disasm Render
// 0x359218: s9 = 438.0 constant, fcmp fY,s9, b.ge keeps
// s9=438, below recomputes fY into s9; call site 0x3592c0
// mov v1,v9 puts clamped fY in pos.y s1, size.x s2=640 --
// koreksi batch61 atas bacaan batch60). Batch59-60
// _ao/_ap/_aq PrintString y orig 991.125 (pos.y 440.5) /
// rev 1060.0 (pos.y 471.1 unclamped): neither matches the
// 438 clamp above, sebab BELUM TERBUKTI (konstanta target
// terkunci beda dari lib lokal, adj DrawTextDirect, atau
// clamp rev tak efektif di build perangkat). Mode-23 _ar
// menghindari wilayah clamp (fake GetHeight 120).
float TitleSafeFontTop() {
    float h = ScreenHeight();
    CFontSetScale(h * 1.35f / 480.0f);
    float fY = (h - CFontGetHeight(false)) * 480.0f / h;
    if (fY < 438.0f) {
        CFontSetScale(h * 1.35f / 480.0f);
        fY = (h - CFontGetHeight(false)) * 480.0f / h;
    }
    return fY > 438.0f ? 438.0f : fY;
}

// CVector2D::Normalise inline: zero vector becomes (1, y).
CVector2D Normalise(CVector2D v) {
    float magSqr = v.y * v.y + v.x * v.x;
    if (magSqr > 0.0f) {
        float inv = 1.0f / std::sqrt(magSqr);
        return CVector2D(v.x * inv, v.y * inv);
    }
    return CVector2D(1.0f, v.y);
}

uint8 AlphaByte(float alpha) {
    return static_cast<uint8>(static_cast<int32>(alpha * 255.0f));
}

} // namespace

// 0x357E34
FlowScreen::FlowScreen(bool withBack, bool isPauseScreen_)
    : MenuScreen(withBack), isPauseScreen(isPauseScreen_) {
    items = {0, 0, nullptr};
    if (MenuIsPlayingGame(true) &&
        !gMobileMenuRaw.initializedForSignOut) {
        presentsTex = nullptr;
        curCharTex = nullptr;
        newCharTex = nullptr;
        // PreviousBriefs[0].pMessage at +8 (TERAMATI).
        hasBriefs = *reinterpret_cast<void**>(previousBriefsRaw + 8) !=
                    nullptr;
    } else {
        presentsTex = GetTextureRef("menu_mainpresents");
        hasBriefs = false;
        curCharTex = GetCharTex();
        newCharTex = nullptr;
        do {
            DestroyTexture(newCharTex);
            newCharTex = GetCharTex();
        } while (newCharTex == curCharTex);
        charCountdown = 5.0f;
        panelFlip = std::rand() % 3;
    }
    selectOnScroll = false;
    selectedItem = 0;
    curItemOffset = 0.0f;
}

// 0x359A10 (D0 0x359AE8 is D2 + operator delete)
FlowScreen::~FlowScreen() {
    DestroyTexture(curCharTex);
    DestroyTexture(newCharTex);
    DestroyTexture(presentsTex);
    for (uint32 i = 0; i < items.numEntries; i++)
        DestroyTexture(items.dataPtr[i].itemTex);
    items.numEntries = 0;
    if (items.dataPtr) {
        std::free(items.dataPtr);
        items.dataPtr = nullptr;
    }
    items.numAlloced = 0;
}

// 0x3598B4
void FlowScreen::GainedFocus() {
    curItemOffset = static_cast<float>(selectedItem);
}

// 0x3598C4 — adopt the previous flow screen's char textures
// (refCount++ on the new ones before destroying the old).
void FlowScreen::SetPreviousScreen(MenuScreen* prev) {
    if (!prev->IsFlowScreen())
        return;
    FlowScreen* flow = static_cast<FlowScreen*>(prev);
    RwTexture* oldCur = curCharTex;
    RwTexture* oldNew = newCharTex;
    curCharTex = flow->curCharTex;
    newCharTex = flow->newCharTex;
    if (curCharTex)
        curCharTex->refCount++;
    if (newCharTex)
        newCharTex->refCount++;
    if (oldCur)
        RwTextureDestroy(oldCur);
    if (oldNew)
        RwTextureDestroy(oldNew);
    charCountdown = flow->charCountdown;
    panelFlip = flow->panelFlip;
}

// 0x35995C
bool FlowScreen::IsFlowScreen() { return true; }

// 0x359964
bool FlowScreen::IsPauseScreen() { return isPauseScreen; }

// 0x359A08
bool FlowScreen::IsFlow() { return true; }

// 0x35A0A8
void FlowScreen::OnBack() {
    RawMobileMenu& menu = gMobileMenuRaw;
    if (menu.stackNumEntries >= 2)
        menu.stackData[menu.stackNumEntries - 2]->SetPreviousScreen(
            menu.stackData[menu.stackNumEntries - 1]);
    MobileMenuRemoveTopScreen(&menu, false, false);
}

// 0x35A244 — PushScreen(new StatsScreen, false), inlined in
// the original (allocation size 0x58 TERAMATI).
void FlowScreen::OnStats() {
    void* mem = operator new(0x58);
    StatsScreenCtor(mem);
    PushScreen(static_cast<MenuScreen*>(mem), false);
}

// 0x35A2B0 — PushScreen(new BriefScreen, false), size 0x70.
void FlowScreen::OnBriefs() {
    void* mem = operator new(0x70);
    BriefScreenCtor(mem);
    PushScreen(static_cast<MenuScreen*>(mem), false);
}

// 0x3669E8
void FlowScreen::DrawFeatheredQuad(CVector2D* pos, CRGBA* colours) {
    float dx = 640.0f / static_cast<float>(OSScreenGetWidth()) *
               0.25f;
    float dy = 480.0f / static_cast<float>(OSScreenGetHeight()) *
               0.25f;
    CVector2D copy[4];
    for (int i = 0; i < 4; i++) {
        colours[i].a = static_cast<uint8>(colours[i].a / 3);
        pos[i].x -= dx;
        pos[i].y -= dy;
        copy[i] = pos[i];
    }
    DrawQuad(copy, colours);
    for (int i = 0; i < 4; i++) {
        pos[i].x += dx + dx;
        pos[i].y += dy + dy;
    }
    DrawQuad(pos, colours);
}

// 0x359B0C
void FlowScreen::Update(float dt) {
    RawMobileMenu& menu = gMobileMenuRaw;
    int32 startSelect = selectedItem;

    if (LeftPressed()) {
        selectOnScroll = false;
        selectedItem--;
        if (selectedItem < 0) {
            selectedItem = 0;
            PlaySound(4); // PlayErrorSound
        }
    }
    if (RightPressed()) {
        selectOnScroll = false;
        int32 old = selectedItem;
        selectedItem = old + 1;
        if (static_cast<uint32>(selectedItem) >= items.numEntries) {
            selectedItem = old;
            PlaySound(4);
        }
    }
    // SelectPressed / BackPressed only act once the top
    // screen's opacity reaches 1 (MobileMenu::GetOpacity
    // inline reads the stack top at +0x10, TERAMATI).
    auto topOpacity = [&]() {
        MenuScreen* top =
            menu.stackData[menu.stackNumEntries - 1];
        return *reinterpret_cast<float*>(
            reinterpret_cast<uint8*>(top) + 0x10);
    };
    if (CHIDImplements(0x40) && CHIDIsReleased(0x40) &&
        topOpacity() >= 1.0f) {
        selectOnScroll = false;
        items.dataPtr[selectedItem].selected();
        PlaySound(1); // PlaySelectSound
        return;
    }
    if (hasBack && BackPressed() && topOpacity() >= 1.0f) {
        selectOnScroll = false;
        OnBack();
        PlaySound(2); // PlayBackSound
        return;
    }

    float offsetSpeed =
        (static_cast<float>(selectedItem) - curItemOffset) * 0.1f;

    if (menu.pointerMode) {
        CVector2D pointer = menu.pointerCoords[lastDevice];
        int32 state = menu.pointerState[lastDevice];
        if (state == 2) {
            selectOnScroll = false;
            totalOffset = 0.0f;
            timeClicked = OSTimeMS();
        } else if (state == 3) {
            float x = lastMouseCoords.x - pointer.x;
            float offset = curItemOffset + x * 0.007f;
            totalOffset += std::fabs(x * 0.007f);
            float clamped =
                Clamp(offset, -1.0f,
                      static_cast<float>(items.numEntries) + 1.0f);
            curItemOffset = clamped;
            selectedItem = static_cast<int32>(clamped + 0.5f);
            offsetSpeed = 0.0f;
        } else if (state == 0) {
            if (totalOffset > 0.15f && totalOffset < 0.5f) {
                int32 sel =
                    static_cast<int32>(curItemOffset + 0.85f);
                if (sel != selectedItem) {
                    selectedItem = sel;
                } else {
                    sel = static_cast<int32>(curItemOffset + 0.15f);
                    if (sel != selectedItem)
                        selectedItem = sel;
                }
            } else if (totalOffset < 0.1f &&
                       static_cast<uint32>(OSTimeMS() -
                                           timeClicked) <= 199 &&
                       pointer.y > 320.0f) {
                if (pointer.x < 120.0f) {
                    selectedItem -= 2;
                } else if (pointer.x < 240.0f) {
                    selectOnScroll = true;
                    selectedItem--;
                } else if (pointer.x > 520.0f) {
                    selectedItem += 2;
                } else if (pointer.x > 400.0f) {
                    selectOnScroll = true;
                    selectedItem++;
                } else {
                    selectOnScroll = false;
                    items.dataPtr[selectedItem].selected();
                    PlaySound(1);
                    return;
                }
            }
        } else {
            if (std::fabs(offsetSpeed) < 0.003f && selectOnScroll) {
                selectOnScroll = false;
                items.dataPtr[selectedItem].selected();
                PlaySound(1);
                return;
            }
        }
    }

    if (selectedItem < 0) {
        selectedItem = 0;
    } else if (static_cast<uint32>(selectedItem) >
               items.numEntries - 1) {
        // Unsigned compare: no clamp when items is empty
        // (numEntries - 1 wraps), TERAMATI.
        selectedItem = static_cast<int32>(items.numEntries - 1);
    }
    if (selectedItem != startSelect)
        PlaySound(3); // PlayNavSound
    curItemOffset += offsetSpeed;
    lastMouseCoords = menu.pointerCoords[lastDevice];

    MenuScreen::Update(dt);

    if (!MenuIsPlayingGame(true) || menu.initializedForSignOut) {
        charCountdown += dt * -0.35f;
        if (charCountdown < 0.0f) {
            panelFlip = std::rand() % 3;
            charCountdown = 5.0f;
            DestroyTexture(curCharTex);
            curCharTex = newCharTex;
            newCharTex = nullptr;
            do {
                DestroyTexture(newCharTex);
                newCharTex = GetCharTex();
            } while (newCharTex == curCharTex);
        }
    }
    TextureDatabaseUpdateStreaming(dt, true);
}

// 0x358794
void FlowScreen::Render(int stackPos) {
    RawMobileMenu& menu = gMobileMenuRaw;
    bool keepAlpha = stackPos > 0;

    if (!(MenuIsPlayingGame(true) && !menu.initializedForSignOut)) {
        DrawSprite(presentsTex, CRGBA(255, 255, 255, 255),
                   CVector2D(230.0f, 7.0f), CVector2D(410.0f, 19.0f),
                   keepAlpha);

        // pieceAlphas[3][6] (4352-4377): six staggered fades.
        float a[6];
        for (int k = 0; k < 6; k++)
            a[k] = Clamp((charCountdown - k * 0.125f) * 2.0f, 0.0f,
                         1.0f);
        const float pieceAlphas[3][6] = {
            {a[0], a[1], a[2], a[3], a[4], a[5]},
            {a[5], a[4], a[3], a[2], a[1], a[0]},
            {a[0], a[2], a[4], a[4], a[2], a[0]},
        };
        // pieceU (4379): per-piece u ranges for both textures.
        static const float pieceU[6][4] = {
            {0.0f, 0.125f, 0.0f, 0.217f},
            {0.125f, 0.337f, 0.217f, 0.402f},
            {0.337f, 0.5f, 0.402f, 0.5f},
            {0.5f, 0.661f, 0.5f, 0.596f},
            {0.661f, 0.874f, 0.596f, 0.78f},
            {0.874f, 1.0f, 0.78f, 1.0f},
        };
        float cap = a[0]; // loop-carried, see quirk note
        for (int i = 0; i < 6; i++) {
            float piece = pieceAlphas[panelFlip][i];
            float curAlpha = Clamp(piece * 4.0f - 0.5f, 0.0f, cap);
            float newAlpha = piece > 0.25f
                                 ? 1.0f - (piece / 0.8f - 0.25f)
                                 : cap;
            cap = newAlpha;
            const float* u = pieceU[i];
            CVector2D coords[4] = {
                {u[0] * 640.0f, 0.0f},
                {u[1] * 640.0f, 0.0f},
                {u[2] * 640.0f, 360.0f},
                {u[3] * 640.0f, 360.0f},
            };
            CVector2D uvs[4] = {
                {u[0], 0.0f}, {u[1], 0.0f}, {u[2], 1.0f}, {u[3], 1.0f}};
            CRGBA colour(255, 255, 255, AlphaByte(curAlpha));
            if (colour.a != 0) {
                CRGBA colours[4] = {colour, colour, colour, colour};
                CVector2D pos[4] = {coords[0], coords[1], coords[2],
                                    coords[3]};
                DrawSprite(curCharTex, pos, uvs, colours, keepAlpha);
            }
            colour = CRGBA(255, 255, 255, AlphaByte(newAlpha));
            if (colour.a != 0) {
                CRGBA colours[4] = {colour, colour, colour, colour};
                CVector2D pos[4] = {coords[0], coords[1], coords[2],
                                    coords[3]};
                DrawSprite(newCharTex, pos, uvs, colours, keepAlpha);
            }
        }
    }

    // Select help, only on the sole screen outside a game.
    if (menu.stackNumEntries == 1 && !MenuIsPlayingGame(true) &&
        CHIDImplements(0x40) && CHIDGetInputType() == 1) {
        float w = ScreenWidth();
        float posX = ScreenToMenuX(w - std::fmax(w * 0.0f, 12.5f)) -
                     120.0f;
        DrawTextDirect(CTextGet(theTextRaw, "FEH_SEL"), TA_Right, 0,
                       CRGBA(255, 255, 255, 255), true,
                       CVector2D(posX, 431.0f),
                       CVector2D(120.0f, 27.0f), false, nullptr);
        CVector2D uvA(0.0f, 0.0f), uvB(1.0f, 1.0f);
        RwTexture** pSprite =
            CHIDGetHelpSprite(nullptr, 0x40, &uvA, &uvB);
        if (pSprite)
            DrawSprite(*pSprite, CRGBA(255, 255, 255, 255),
                       CVector2D(posX - 25.0f, 436.0f),
                       CVector2D(posX - 5.0f, 456.0f), uvA, uvB);
    }

    // Item carousel on a circle centred (320, -700).
    for (uint32 i = 0; i < items.numEntries; i++) {
        float relOffset =
            static_cast<float>(i) - curItemOffset;
        float itemAngle = relOffset + relOffset * 0.1f;
        float absRel = std::fabs(relOffset);
        float leftAngle =
            std::fmin(std::fabs(relOffset - 0.4f), 2.0f);
        float rightAngle =
            std::fmin(std::fabs(relOffset + 0.4f), 2.0f);
        float iconAbsAmt = (itemAngle - 0.45f) * 0.12f;
        float angleSelectAmt = (itemAngle + 0.45f) * 0.12f;
        CRGBA iconColor(
            255, 255, 255,
            static_cast<uint8>(static_cast<int32>(
                std::fmin(absRel, 2.0f) * -127.0f + 254.0f)));
        float angleSelectOffset =
            (std::fmin(absRel, 1.0f) * 0.8f + 0.025f) * 0.1f -
            0.5f;
        float leftOuter = (itemAngle - angleSelectOffset) * 0.12f;
        float rightOuter = (itemAngle + angleSelectOffset) * 0.12f;
        CVector2D ul(320.0f + std::sin(iconAbsAmt) * 1050.0f,
                     -700.0f + std::cos(iconAbsAmt) * 1050.0f);
        CVector2D ur(320.0f + std::sin(angleSelectAmt) * 1050.0f,
                     -700.0f + std::cos(angleSelectAmt) * 1050.0f);
        CVector2D ll(320.0f + std::sin(leftOuter) * 1130.0f,
                     -700.0f + std::cos(leftOuter) * 1130.0f);
        CVector2D lr(320.0f + std::sin(rightOuter) * 1130.0f,
                     -700.0f + std::cos(rightOuter) * 1130.0f);
        bool selected = static_cast<int32>(i) == selectedItem;
        CRGBA curColorL =
            selected ? CRGBA(240, 240, 240, 255)
                     : CRGBA(180, 180, 180,
                             static_cast<uint8>(static_cast<int32>(
                                 leftAngle * -127.0f + 254.0f)));
        CRGBA curColorR =
            selected ? CRGBA(240, 240, 240, 255)
                     : CRGBA(180, 180, 180,
                             static_cast<uint8>(static_cast<int32>(
                                 rightAngle * -127.0f + 254.0f)));
        float leftY = ul.y + leftAngle * 5.0f;
        float rightY = ur.y + rightAngle * 5.0f;
        const float thickness = 1.7f;

        {
            CVector2D coords[4] = {
                {ul.x - thickness, leftY - thickness},
                {ur.x + thickness, rightY - thickness},
                {ul.x - thickness, leftY + thickness},
                {ur.x + thickness, rightY + thickness},
            };
            CRGBA colours[4] = {curColorL, curColorR, curColorL,
                                curColorR};
            DrawFeatheredQuad(coords, colours);
        }
        CVector2D upperDir =
            Normalise(CVector2D(ur.x - ul.x, rightY - leftY));
        {
            CRGBA colours[4] = {curColorL, curColorL,
                                CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0)};
            CVector2D coords[4] = {
                {ul.x - thickness, leftY + thickness},
                {ul.x - thickness + upperDir.x * thickness * 2.0f,
                 leftY + thickness + upperDir.y * thickness * -700.0f},
                {ll.x - thickness, ll.y + thickness},
                {ll.x + thickness, ll.y + thickness},
            };
            DrawFeatheredQuad(coords, colours);
        }
        {
            CRGBA colours[4] = {curColorR, curColorR,
                                CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0)};
            CVector2D coords[4] = {
                {ur.x + thickness - upperDir.x * thickness * 2.0f,
                 rightY + thickness - upperDir.y * thickness * 2.0f},
                {ur.x + thickness, rightY + thickness},
                {lr.x - thickness, lr.y + thickness},
                {lr.x + thickness, lr.y + thickness},
            };
            DrawFeatheredQuad(coords, colours);
        }

        CVector2D iconCenter(
            (ul.x + ur.x + ll.x + lr.x) * 0.25f,
            (leftY + rightY + ll.y + lr.y) * 0.25f);
        float iconSize = selected ? 21.0f : 18.0f;
        DrawSprite(items.dataPtr[i].itemTex, iconColor,
                   CVector2D(iconCenter.x - iconSize,
                             iconCenter.y - iconSize),
                   CVector2D(iconCenter.x + iconSize,
                             iconCenter.y + iconSize),
                   false);

        float fadeAmt = std::fmin(absRel, 2.0f);
        if (fadeAmt < 0.5f) {
            float fade = 1.0f - fadeAmt * 2.0f;
            float fY = TitleSafeFontTop();
            DrawTextDirect(
                CTextGet(theTextRaw, items.dataPtr[i].text),
                TA_Center, 0,
                CRGBA(240, 240, 240, AlphaByte(fade * fade)), false,
                CVector2D(0.0f, fY), CVector2D(640.0f, 27.0f),
                false, nullptr);
        }
    }

    // Map-mode dim quad + view help. Opacity is swapped for
    // 1 - mapModeOpacity and restored afterwards.
    if (MenuIsPlayingGame(true) || menu.initializedForSignOut) {
        float tempOpacity = opacity;
        opacity = 1.0f - mapModeOpacity;
        float w = ScreenWidth();
        float h = ScreenHeight();
        statsStart = 320.0f - 240.0f * (w / h);
        briefsEnd = 320.0f + 240.0f * (w / h);
        CRGBA cols[4] = {CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128),
                         CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0)};
        uint8 alpha = static_cast<uint8>(static_cast<int32>(
            opacity * static_cast<float>(
                          static_cast<uint32>(ScreenWidthInt()))));
        for (int i = 0; i < 4; i++)
            cols[i].a = alpha;
        // DrawQuad(CVector2D(statsStart, 0),
        //          CVector2D(briefsEnd, 50), cols) inlined;
        // maVertices[1].t is not written (stale, TERAMATI).
        RwRenderStateSet(1, nullptr);
        float x0 = w * 0.5f + (statsStart - 320.0f) * h / 480.0f;
        float x1 = w * 0.5f + (briefsEnd - 320.0f) * h / 480.0f;
        float y1 = 50.0f * h / 480.0f;
        const float xs[4] = {x0, x1, x0, x1};
        const float ys[4] = {0.0f, 0.0f, y1, y1};
        for (int i = 0; i < 4; i++) {
            RwOpenGLVertex& v = maVertices[i];
            v.x = xs[i];
            v.y = ys[i];
            v.z = 1.0f;
            v.rhw = 1.0f;
            v.r = cols[i].r;
            v.g = cols[i].g;
            v.b = cols[i].b;
            v.a = cols[i].a;
            v.s = (i == 1 || i == 3) ? 1.0f : 0.0f;
            if (i != 1)
                v.t = (i >= 2) ? 1.0f : 0.0f;
        }
        RwIm2DRenderPrimitiveBugfix(4, maVertices, 4);

        if (MenuIsPlayingGame(true) &&
            !menu.initializedForSignOut) {
            auto drawViewText = [this](const char* tag) {
                float fY = std::fmax(ScreenHeight() * 0.0f, 15.0f);
                DrawTextDirect(CTextGet(theTextRaw, tag), TA_Center,
                               2, CRGBA(224, 224, 224, 255), true,
                               CVector2D(0.0f, fY),
                               CVector2D(640.0f, 21.0f), false,
                               nullptr);
            };
            if (CHIDGetInputType() == 0) {
                drawViewText("MOB_VWM");
            } else if (CHIDGetInputType() == 2) {
                drawViewText("MOB_VW2");
            } else if (CHIDGetInputType() == 1) {
                if (CHIDImplements(0x42)) {
                    float virtualX = ScreenToMenuX(
                        std::fmax(ScreenWidth() * 0.0f, 20.0f));
                    float fY = TitleSafeFontTop();
                    DrawTextDirect(CTextGet(theTextRaw, "FEH_MAP"),
                                   TA_Left, 0,
                                   CRGBA(240, 240, 240, 255), true,
                                   CVector2D(virtualX, fY),
                                   CVector2D(120.0f, 27.0f), false,
                                   nullptr);
                    CVector2D uvA(0.0f, 0.0f), uvB(1.0f, 1.0f);
                    RwTexture** pSprite =
                        CHIDGetHelpSprite(nullptr, 0x42, &uvA, &uvB);
                    if (pSprite)
                        DrawSprite(*pSprite,
                                   CRGBA(255, 255, 255, 255),
                                   CVector2D(virtualX + 5.0f,
                                             fY + 5.0f),
                                   CVector2D(virtualX + 25.0f,
                                             fY + 25.0f),
                                   uvA, uvB);
                } else {
                    drawViewText("MOB_VWM");
                }
            }
        }
        opacity = tempOpacity;
    }

    if (hasBack)
        DrawBack(true);
}
