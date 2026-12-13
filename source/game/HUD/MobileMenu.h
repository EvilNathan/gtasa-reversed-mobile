#pragma once

#include "../../core/Types.h"
#include "../Renderer/Sprite2d.h" // CRGBA, CVector2D, RwTexture, RwOpenGLVertex

// MobileMenu — original FrontEnd/MobileMenu.h:115 (DWARF, size
// 0xD0, no vtable) + FrontEnd/MobileMenu.cpp. All 34 ledger
// symbols (33 unique addresses; C1/C2 alias) reimplemented in
// MobileMenu.cpp from the arm64 disassembly at
// 0x352E04..0x367A34 (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - This is the canonical MobileMenu + gMobileMenu definition.
//   Pad.cpp, Streaming.cpp, Camera.cpp, ControllerConfig.cpp,
//   PostEffects.cpp, Radar.cpp, MenuManager.cpp and
//   TouchInterface.cpp reach gMobileMenu as raw storage
//   (extern char/uint8[] asm("gMobileMenu")); replace those
//   externs with this header. Their offsets match the layout
//   below (TERAMATI): +0x24 screenStack.numEntries, +0x30
//   pendingScreen, +0x6C m_WantsToRestartGame, +0x6D WantsToLoad,
//   +0x70 SelectedSlot, +0x78..0x88 map floats, +0x8C
//   DisplayingMap, +0x8D isMapMode.
// - MenuScreen below is the minimal declaration this TU needs
//   (layout + vtable order TERAMATI from DWARF and the
//   _ZTV10MenuScreen relocations). The MenuScreen class itself
//   (28 ledger symbols) is not reversed yet; its worker should
//   take over this definition, keeping the virtual order:
//   ~, Update, Render, GainedFocus, SetPreviousScreen,
//   IsFlowScreen, IsPauseScreen, IsSaveLoadDeleteScreen,
//   OnBack, DrawBack, IsFlow.
// - DWARF also declares GetOpacity/IsActive/IsPauseScreenActive/
//   IsSaveLoadDeleteScreen on MobileMenu, but they have no
//   symbol in the locked build (inlined at call sites), so they
//   are not declared here. Their exact inlined form is
//   BELUM TERBUKTI from this TU alone.

using bool8 = uint8; // DWARF typedef of unsigned char

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// OSPointerState (OSWrapper): only the values 0/1/2 are
// TERAMATI in this TU; enumerator names are BELUM TERBUKTI.
enum OSPointerState : int32 {
    OSPointerState_0 = 0,
    OSPointerState_1 = 1,
    OSPointerState_2 = 2,
};

// OSArray<T> (LIBArray.h:19, size 0x10). Growth in the inlined
// pushBack (TERAMATI): newCap = 4*(numEntries+1)/3 + 3, malloc +
// memcpy + free of the old buffer (not realloc).
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08
};
VALIDATE_SIZE(OSArray<void*>, 0x10);
VALIDATE_OFFSET(OSArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<void*>, dataPtr, 0x8);

// MenuScreen (MobileMenu.h, size 0x18). Minimal, see note above.
class MenuScreen {
public:
    RwTexture* arrowTex; // 0x08
    float opacity;       // 0x10
    bool hasBack;        // 0x14

    MenuScreen(bool hasBack_); // external 0x35387C
    virtual ~MenuScreen();     // external 0x3538D0
    virtual void Update(float dt);          // 0x353910
    virtual void Render(int);               // pure in base vtable
    virtual void GainedFocus();             // 0x357E0C
    virtual void SetPreviousScreen(MenuScreen* prev); // 0x357E10
    virtual bool IsFlowScreen();            // 0x357E14
    virtual bool IsPauseScreen();           // 0x357E1C
    virtual bool IsSaveLoadDeleteScreen();  // 0x357E24
    virtual void OnBack();                  // 0x355AFC
    virtual void DrawBack(bool);            // 0x3539BC
    virtual bool IsFlow();                  // 0x357E2C
};
VALIDATE_SIZE(MenuScreen, 0x18);
VALIDATE_OFFSET(MenuScreen, arrowTex, 0x8);
VALIDATE_OFFSET(MenuScreen, opacity, 0x10);
VALIDATE_OFFSET(MenuScreen, hasBack, 0x14);

class MobileMenu {
public:
    CVector2D bgUVSize;       // 0x00
    CVector2D bgTargetCoords; // 0x08
    CVector2D bgCurCoords;    // 0x10
    CVector2D bgStartCoords;  // 0x18

protected:
    OSArray<MenuScreen*> screenStack; // 0x20
    MenuScreen* pendingScreen;        // 0x30
    RwTexture* bgTex;                 // 0x38
    RwTexture* sliderEmpty;           // 0x40
    RwTexture* sliderFull;            // 0x48
    RwTexture* sliderNub;             // 0x50
    RwTexture* controlsBack;          // 0x58
    RwTexture* controlsBack2;         // 0x60

public:
    int32 waypoint_blip;          // 0x68
    bool8 m_WantsToRestartGame;   // 0x6C
    bool WantsToLoad;             // 0x6D
    // 0x6E..0x6F padding
    int32 SelectedSlot;           // 0x70
    bool CurrentGameNotResumable; // 0x74
    bool InitializedForSignOut;   // 0x75
    // 0x76..0x77 padding
    float NEW_MAP_SCALE;          // 0x78
    float MAP_OFFSET_X;          // 0x7C
    float MAP_OFFSET_Y;          // 0x80
    float MAP_AREA_X;             // 0x84
    float MAP_AREA_Y;             // 0x88
    bool DisplayingMap;           // 0x8C
    bool isMapMode;               // 0x8D
    bool pointerMode;             // 0x8E
    bool isMouse;                 // 0x8F
    CVector2D pointerCoords[4];   // 0x90
    OSPointerState pointerState[4]; // 0xB0
    uint32 pointerPress[4];       // 0xC0

    MobileMenu();  // 0x355DA8
    ~MobileMenu(); // 0x357C60 (D2 only in ledger)

    CVector2D GetRandomBGCoords(); // 0x355D38
    CVector2D CalcBGUVSize();      // 0x355D10
    void ClampBGCoords(CVector2D& coords); // 0x3568E0

protected:
    void AddScreen(MenuScreen* screen, bool immediate); // 0x3545F8
    void RemoveTopScreen(bool popAll, bool keepPending); // 0x354738
    void PrepareToRender(); // 0x356818
    void ProcessPending();  // 0x356920

public:
    void Initialize();       // 0x355B74
    void InitForTitle();     // 0x357588
    void InitForDownload();  // 0x3575F0
    void InitForSignedOut(); // 0x357638
    void InitForPause();     // 0x357130
    void InitForSave();      // 0x357700
    void InitForRetry();     // 0x357830
    void InitForNag();       // 0x357AF4
    void LoadFailed();       // 0x357940
    void SaveFailed();       // 0x357A04
    void Render();           // 0x355DFC
    void Update();           // 0x356A7C
    void Unload();           // 0x3574EC
    void Load();             // 0x35729C
    void UpdateDownload(int progress, bool finished); // 0x352E04
    void Exit();             // 0x357224
    bool IsMainMenuScreen(); // 0x357214
    void PopAllScreens();    // 0x356A40
    void InitGameVars();     // 0x367A34 (MobileMenuImpl.cpp)

    static void DrawQuad(CVector2D a, CVector2D b, CRGBA* colours); // 0x35491C
    static void DrawQuad(CVector2D* pos, CRGBA* colours);           // 0x354CA4
    static void DrawSprite(RwTexture* tex, CVector2D* pos,
                           CVector2D* uv, CRGBA* colours);          // 0x354DA4
    static void DrawSprite(RwTexture* tex, CRGBA colour, CVector2D a,
                           CVector2D b, CVector2D uvA, CVector2D uvB); // 0x354EC4
    static void DrawSprite(RwTexture* tex, CRGBA colour,
                           CVector2D a, CVector2D b);               // 0x355144
};
VALIDATE_SIZE(MobileMenu, 0xD0);
VALIDATE_OFFSET(MobileMenu, bgUVSize, 0x0);
VALIDATE_OFFSET(MobileMenu, bgTargetCoords, 0x8);
VALIDATE_OFFSET(MobileMenu, bgCurCoords, 0x10);
VALIDATE_OFFSET(MobileMenu, bgStartCoords, 0x18);
VALIDATE_OFFSET(MobileMenu, waypoint_blip, 0x68);
VALIDATE_OFFSET(MobileMenu, m_WantsToRestartGame, 0x6C);
VALIDATE_OFFSET(MobileMenu, WantsToLoad, 0x6D);
VALIDATE_OFFSET(MobileMenu, SelectedSlot, 0x70);
VALIDATE_OFFSET(MobileMenu, CurrentGameNotResumable, 0x74);
VALIDATE_OFFSET(MobileMenu, InitializedForSignOut, 0x75);
VALIDATE_OFFSET(MobileMenu, NEW_MAP_SCALE, 0x78);
VALIDATE_OFFSET(MobileMenu, MAP_OFFSET_X, 0x7C);
VALIDATE_OFFSET(MobileMenu, MAP_OFFSET_Y, 0x80);
VALIDATE_OFFSET(MobileMenu, MAP_AREA_X, 0x84);
VALIDATE_OFFSET(MobileMenu, MAP_AREA_Y, 0x88);
VALIDATE_OFFSET(MobileMenu, DisplayingMap, 0x8C);
VALIDATE_OFFSET(MobileMenu, isMapMode, 0x8D);
VALIDATE_OFFSET(MobileMenu, pointerMode, 0x8E);
VALIDATE_OFFSET(MobileMenu, isMouse, 0x8F);
VALIDATE_OFFSET(MobileMenu, pointerCoords, 0x90);
VALIDATE_OFFSET(MobileMenu, pointerState, 0xB0);
VALIDATE_OFFSET(MobileMenu, pointerPress, 0xC0);

extern MobileMenu gMobileMenu; // 0x8BE780 in the locked build

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
