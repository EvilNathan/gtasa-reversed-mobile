#pragma once

#include "../../core/Types.h"
#include "../Core/ControllerConfig.h" // eMouseButtons, eJOY_BUTTONS, CPad

// CMenuManager — FrontEnd/Frontend.cpp + Frontend_PC.cpp in the
// original (DWARF Frontend.h:290, byte_size 0x1B60, no vtable: first
// member at offset 0). All 64 ledger symbols (62 unique addresses;
// C1/C2 and D1/D2 are aliases) reimplemented in MenuManager.cpp
// from the arm64 disassembly at 0x5132BC..0x51BEE4 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout, enum values and signatures are DWARF of the locked build
// (TERAMATI). bool8 in DWARF is uint8 here (same ABI/mangling);
// plain bool stays bool. DWARF also declares ReinitControls,
// ProcessControllerInput, DoGameResume, RenderHeadingOptionsMenu
// and GetCurrentScreen, but they have no symbol in the locked
// build, so they are not declared here.
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA / CRect / CSprite2d below are minimal copies (layout
//   TERAMATI from DWARF + use). HUD/Radar.h carries its own CRGBA /
//   CSprite2d (without ctor/dtor/SetTexture(char*,char*)) and takes
//   CRect from Core/Entity.h; including Radar.h next to this header
//   is a redefinition until the coordinator dedupes them into
//   Renderer/Maths headers. CRGBA declares a user dtor because the
//   original does (DWARF color.h:22): that makes it non-trivial
//   for calls, so by-value CRGBA arguments pass by invisible
//   reference exactly like the original (TERAMATI at every
//   CFont::SetColor call site).
// - sMenuScreen/sMenuOption + aScreens are the FrontEnd/Menus.cpp
//   screen table (DWARF sMenuScreen[51] at 0x886B58, Menus.h:312).
//   The struct definition is not in DWARF (declaration only), so
//   the layout below is TERAMATI from the .data contents plus
//   every access in this class; member names are INFERENSI.
// - ControllerConfig.cpp reaches FrontEndMenuManager as raw
//   storage under the same symbol; integration must drop that
//   extern in favour of the typed one below.

using bool8 = uint8; // DWARF typedef of unsigned char

struct RwRaster;
enum RwTextureAddressMode : int32;

// CRGBA (Renderer/color.h:13, size 4, inherits RwRGBA r/g/b/a).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA(); // external (inlined in the original)
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external 0x6C5998
    ~CRGBA() {} // inlined empty in the original (no symbol;
    // external decl made rev call the gen_stubs BSS stub
    // _ZN5CRGBAD1Ev = execute BSS, batch51 hud.md)
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CRect (Maths/Rect.h:12, size 0x10). top is the maximum y.
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CSprite2d minimal (Renderer/sprite2d.h:22, size 8, one texture
// pointer). Only the methods CMenuManager calls are declared.
class CSprite2d {
public:
    void* m_pTexture; // 0x00 (RwTexture*)

    CSprite2d();  // external 0x6ECC84
    ~CSprite2d(); // external 0x6ECC8C
    void Delete(); // 0x6ECCB8
    void SetTexture(char* name, char* mask); // 0x6ECE54
    void SetAddressing(RwTextureAddressMode mode); // 0x6ECED8
    void SetRecipNearClip(); // 0x6ECCE4 (empty)
    void Draw(CRect const& rect, CRGBA const& colour); // 0x6ED6E0
    void Draw(float x, float y, float w, float h,
              CRGBA const& colour); // 0x6ED440

    static void DrawRect(CRect const& rect,
                         CRGBA const& colour); // 0x6EE91C
    static void InitPerFrame();                // 0x6ECF00
};
VALIDATE_SIZE(CSprite2d, 0x8);

// DWARF Frontend.h:278.
enum LANGUAGE {
    LANGUAGE_ENGLISH = 0,
    LANGUAGE_FRENCH = 1,
    LANGUAGE_GERMAN = 2,
    LANGUAGE_ITALIAN = 3,
    LANGUAGE_SPANISH = 4,
    LANGUAGE_RUSSIAN = 5,
    LANGUAGE_JAPANESE = 6,
    LANGUAGE_KOREAN = 7,
};

// One menu option (size 0x12). Layout TERAMATI from aScreens data +
// accesses; names INFERENSI. action 1 = text-only heading, 2 = back,
// 5 = go to targetScreen, 14/15 = selectable (see ProcessMenuOptions).
struct sMenuOption {
    uint8 action;      // 0x00
    char name[8];      // 0x01 (GXT key, not always NUL-terminated)
    uint8 type;        // 0x09
    int8 targetScreen; // 0x0A
    uint8 pad0B;       // 0x0B (always 0 in data)
    int16 x;           // 0x0C
    int16 y;           // 0x0E
    uint8 align;       // 0x10 (0/1/3 in data)
    uint8 pad11;       // 0x11 (always 0 in data)
};
VALIDATE_SIZE(sMenuOption, 0x12);
VALIDATE_OFFSET(sMenuOption, name, 0x01);
VALIDATE_OFFSET(sMenuOption, type, 0x09);
VALIDATE_OFFSET(sMenuOption, targetScreen, 0x0A);
VALIDATE_OFFSET(sMenuOption, x, 0x0C);
VALIDATE_OFFSET(sMenuOption, y, 0x0E);
VALIDATE_OFFSET(sMenuOption, align, 0x10);

// One frontend screen (size 0xE2 = 10 + 12 * 0x12).
struct sMenuScreen {
    char name[8];           // 0x00 (GXT key)
    int8 prevScreen;        // 0x08 (INFERENSI name)
    int8 field9;            // 0x09 (INFERENSI; small values in data)
    sMenuOption options[12]; // 0x0A
};
VALIDATE_SIZE(sMenuScreen, 0xE2);
VALIDATE_OFFSET(sMenuScreen, prevScreen, 0x08);
VALIDATE_OFFSET(sMenuScreen, options, 0x0A);

// The screen table, libGTASA+0x886B58 (.data, 51 entries).
extern sMenuScreen aScreens[51];

class CMenuManager {
public:
    struct MissionPackStruct { // Frontend.h:492, size 0x105
        uint8 id;              // 0x00
        char name[260];        // 0x01
    };

    uint8 BriefDisplay;                    // 0x0000
    // 0x0001..0x0003 padding
    int32 CurrentGallerySelected;          // 0x0004
    int32 CurrentMaxGalleryImages;         // 0x0008
    int32 CurrentMaxRealPhotos;            // 0x000C
    int32 CurrentSelectedRealPhoto;        // 0x0010
    uint32 ReloadImageTime;                // 0x0014
    bool8 m_PrefsUseVibration;             // 0x0018
    bool8 m_PrefsDisplayHud;               // 0x0019
    // 0x001A..0x001B padding
    int32 waypoint_blip;                   // 0x001C
    bool8 m_DisplayControllerOnFoot;       // 0x0020
    bool8 bPauseWhenInWidescreen;          // 0x0021
    bool8 m_bEnteredViaGallery;            // 0x0022
    bool8 m_bFakeEnteredViaGallery;        // 0x0023
    int32 m_KeyPressedCode;                // 0x0024
    float m_PrefsLOD;                      // 0x0028
    bool8 m_PrefsShowSubtitles;            // 0x002C
    bool8 m_PrefsShowLegend;               // 0x002D
    bool8 m_PrefsUseWideScreen;            // 0x002E
    bool8 m_PrefsFrameLimiter;             // 0x002F
    bool8 m_PrefsAutoRetune;               // 0x0030
    int8 m_PrefsAudioOutputMode;           // 0x0031
    int8 m_PrefsSfxVolume;                 // 0x0032
    int8 m_PrefsMusicVolume;               // 0x0033
    bool8 m_PrefsUseBass;                  // 0x0034
    int8 m_PrefsRadioStation;              // 0x0035
    bool8 recheckNumPhotos;                // 0x0036
    // 0x0037 padding
    int32 CurrentOption;                   // 0x0038
    bool8 ExitToOS;                        // 0x003C
    bool8 InOptionsMenu;                   // 0x003D
    // 0x003E..0x003F padding
    int32 OS_Language;                     // 0x0040
    LANGUAGE m_PrefsKeyboardLanguage;      // 0x0044
    int8 m_PrefsLanguage;                  // 0x0048
    int8 m_previousLanguage;               // 0x0049
    // 0x004A..0x004B padding
    LANGUAGE m_SystemLanguage;             // 0x004C
    bool8 LoadedLanguage;                  // 0x0050
    // 0x0051..0x0053 padding
    int32 ListSelection;                   // 0x0054
    int32 RenderScreenOnce;                // 0x0058
    // 0x005C..0x005F padding
    char* gallery_image_buffer;            // 0x0060
    RwRaster* gpJpgTex;                    // 0x0068
    bool8 m_bStartUpFrontEndRequestedForPads; // 0x0070
    // 0x0071..0x0073 padding
    int32 ScreenXOffset;                   // 0x0074
    int32 ScreenYOffset;                   // 0x0078
    uint32 m_PrefsLastUserTrackID;         // 0x007C
    int8 m_PrefsPlayMode;                  // 0x0080
    bool m_PrefsJoyLeftXInvert;            // 0x0081
    bool m_PrefsJoyLeftYInvert;            // 0x0082
    bool m_PrefsJoyRightXInvert;           // 0x0083
    bool m_PrefsJoyRightYInvert;           // 0x0084
    bool m_PrefsJoyLeftAxisInvert;         // 0x0085
    bool m_PrefsJoyRightAxisInvert;        // 0x0086
    uint8 RedefiningControls;              // 0x0087
    bool8 DisplayTheMouse;                 // 0x0088
    // 0x0089..0x008B padding
    int32 MousePosX;                       // 0x008C
    int32 MousePosY;                       // 0x0090
    bool m_PrefsMipMap;                    // 0x0094
    bool m_PrefsAutoMediaScan;             // 0x0095
    // 0x0096..0x0097 padding
    int32 m_PrefsAntiAliasing;             // 0x0098
    int32 m_PrefsAntiAliasingDisp;         // 0x009C
    int8 m_ControlMethod;                  // 0x00A0
    // 0x00A1..0x00A3 padding
    int32 m_PrefsResolution;               // 0x00A4
    int32 m_PrefsResolutionDisp;           // 0x00A8
    int32 m_PrefsSubSystem;                // 0x00AC
    int32 WinMousePosX;                    // 0x00B0
    int32 WinMousePosY;                     // 0x00B4
    bool m_PrefsSavePhotosToGallery;       // 0x00B8
    bool8 m_MainMenu;                      // 0x00B9
    bool8 m_PrefsMarketing;                // 0x00BA
    // 0x00BB padding
    int32 m_PrefsMobileEffects;            // 0x00BC
    bool8 m_UseDebugScripts;               // 0x00C0
    bool8 m_PrefsShowFPS;                  // 0x00C1
    uint8 CurrentPadInUse;                 // 0x00C2
    bool8 bFrontEnd_ReloadObrTxtGxt;       // 0x00C3
    // 0x00C4..0x00C7 padding
    int32* pControlEdit;                   // 0x00C8
    CSprite2d FrontEndSprites[25];         // 0x00D0
    bool8 TexturesLoaded;                  // 0x0198
    int8 CurrentScreen;                    // 0x0199
    int8 PreviousScreen;                   // 0x019A
    uint8 CurrentSelectedMissionPack;      // 0x019B
    MissionPackStruct MissionPack[25];     // 0x019C
    // 0x1B19..0x1B1B padding
    eMouseButtons MouseButtonJustClicked;  // 0x1B1C
    eJOY_BUTTONS JoyButtonJustClicked;     // 0x1B20
    bool8 MenuIsAbleToQuit;                // 0x1B24
    int8 DisplayWarningScreenForUnboundControls; // 0x1B25
    bool DisplayWarningScreenForUserTrackScanning; // 0x1B26
    // 0x1B27 padding
    int32 DefaultsFadeCounter;             // 0x1B28
    bool8 key_pressed[5];                  // 0x1B2C
    // 0x1B31..0x1B33 padding
    int32 oldMousePosX;                    // 0x1B34
    int32 oldMousePosY;                     // 0x1B38
    int32 MouseInBounds;                   // 0x1B3C
    int32 CurrentMouseOption;              // 0x1B40
    bool m_bJustEnteredOption;             // 0x1B44
    bool8 m_EditingControlOptions;         // 0x1B45
    bool8 m_DeleteAllBoundControls;        // 0x1B46
    bool8 m_DeleteAllNextDefine;           // 0x1B47
    int32 OptionToChange;                  // 0x1B48
    int32 OptionProcessing;                // 0x1B4C
    bool8 CanBeDefined;                    // 0x1B50
    bool8 JustExitedRedefine;              // 0x1B51
    // 0x1B52..0x1B53 padding
    int32 CurrentHelperMessage;            // 0x1B54
    uint32 TimeToStopPadShaking;           // 0x1B58
    // 0x1B5C..0x1B5F padding to byte_size 0x1B60

    CMenuManager();  // 0x5132BC
    ~CMenuManager(); // 0x5136D0
    void Process();                            // 0x516B84
    void DrawFrontEnd();                       // 0x5140B8
    void LoadAllTextures();                    // 0x513990
    void UnloadTextures();                     // 0x5137B8
    void MessageScreen(char* text, bool a, bool b); // 0x5163D8
    void DrawWindow(CRect const& rect, char* title, uint8 a,
                    CRGBA colour, uint8 b, uint8 c); // 0x517E08
    void DrawWindowedText(float x, float y, float w, char* a,
                          char* b, uint8 c); // 0x517F50
    bool8 CheckFrontEndUpInput();              // 0x517BB0
    bool8 CheckFrontEndDownInput();            // 0x517C04
    bool8 CheckFrontEndLeftInput();            // 0x517C58
    bool8 CheckFrontEndRightInput();           // 0x517CAC
    bool8 HasLanguageChanged();                // 0x517DE0
    bool8 CheckMissionPackValidMenu();         // 0x51BD88
    void ChangeLanguage(int8 language);        // 0x516B74
    void LoadSettings();                       // 0x51AD78 tail Menu_LoadSettings()
    void ProcessMissionPackNewGame();          // 0x51BAF0
    void UserInput();                          // 0x5185C8
    int32 DisplaySlider(float x, float y, float w, float h,
                        float a, float b, int32 c); // 0x5164DC
    void SwitchMenuOnAndOff();                 // 0x517B30 (empty)
    void DrawBackground();                     // 0x51417C
    void DrawStandardMenus(uint8 drawTitle);    // 0x514674
    void PrintRadioStationList();              // 0x5166BC
    void PrintStats();                         // 0x5168E0 (empty)
    void SwapTexturesRound(uint8 swapped);     // 0x513CAC
    void PrintMap();                           // 0x514670 (empty)
    void PrintBrief();                         // 0x5168E4 (empty)
    void DoSettingsBeforeStartingAGame();      // 0x517B34 (empty)
    void ScrollRadioStations(int8 direction);  // 0x517B38
    void AdditionalOptionInput(uint8* a, uint8* b); // 0x517D00
    void ProcessUserInput(uint8 a, uint8 b, uint8 c, uint8 d,
                          int8 e);             // 0x517030
    void ProcessStreaming(uint8 a);            // 0x517E04 (empty)
    void ProcessFileActions();                 // 0x516BD8
    void JumpToGenericMessageScreen(int8 screen, const char* a,
                                    const char* b); // 0x5168E8
    void Initialise();                         // 0x5138EC
    float StretchX(float x);                   // 0x514618
    float StretchY(float y);                   // 0x514644
    void SmallMessageScreen(const char* text); // 0x5182F0
    void SwitchToNewScreen(int8 screen);       // 0x5169A4
    void ProcessMenuOptions(int8 a, uint8* b, uint8 c); // 0x517504
    void CheckSliderMovement(int8 a);          // 0x5179D8
    void InitialiseChangedLanguageSettings(bool reinitControls); // 0x513F7C
    uint8 GetNumberOfMenuOptions();            // 0x5172C0
    void SetFrontEndRenderStates();            // 0x514178 (empty)
    void SaveSettings();                       // 0x5199F8 tail Menu_SaveSettings()
    void SetDefaultPreferences(int8 screen);   // 0x513580
    bool8 CheckRedefineControlInput();         // 0x51B8D4
    bool8 ProcessPCMenuOptions(int8 a, uint8 b); // 0x51B430
    void DrawControllerSetupScreen();          // 0x5199FC
    void DrawContollerScreenExtraText(int32 a); // 0x51A46C
    void DrawControllerBound(uint16 a, bool b); // 0x5191C4
    void CheckCodesForControls(int32 a);       // 0x51AA3C
    void RedefineScreenUserInput(uint8* a, uint8* b); // 0x518E10
    void SaveLoadFileError_SetUpErrorScreen(); // 0x51ACEC
    void CentreMousePointer();                 // 0x51AD74 (empty)
    void SetHelperText(int32 a);               // 0x51B410
    void ResetHelperText();                    // 0x51B420
    void DisplayHelperText(char* text);        // 0x51A728
    bool8 CheckHover(int32 x1, int32 x2, int32 y1, int32 y2); // 0x51AD3C
    void SaveStatsToFile();                    // 0x51AD7C
    void DrawQuitGameScreen();                 // 0x519988
};

VALIDATE_SIZE(CMenuManager::MissionPackStruct, 0x105);
VALIDATE_OFFSET(CMenuManager::MissionPackStruct, name, 0x01);
VALIDATE_SIZE(CMenuManager, 0x1B60);
VALIDATE_OFFSET(CMenuManager, BriefDisplay, 0x0000);
VALIDATE_OFFSET(CMenuManager, CurrentGallerySelected, 0x0004);
VALIDATE_OFFSET(CMenuManager, m_PrefsLOD, 0x0028);
VALIDATE_OFFSET(CMenuManager, CurrentOption, 0x0038);
VALIDATE_OFFSET(CMenuManager, OS_Language, 0x0040);
VALIDATE_OFFSET(CMenuManager, m_PrefsKeyboardLanguage, 0x0044);
VALIDATE_OFFSET(CMenuManager, gallery_image_buffer, 0x0060);
VALIDATE_OFFSET(CMenuManager, MousePosX, 0x008C);
VALIDATE_OFFSET(CMenuManager, m_PrefsAntiAliasing, 0x0098);
VALIDATE_OFFSET(CMenuManager, m_ControlMethod, 0x00A0);
VALIDATE_OFFSET(CMenuManager, m_PrefsMobileEffects, 0x00BC);
VALIDATE_OFFSET(CMenuManager, pControlEdit, 0x00C8);
VALIDATE_OFFSET(CMenuManager, FrontEndSprites, 0x00D0);
VALIDATE_OFFSET(CMenuManager, TexturesLoaded, 0x0198);
VALIDATE_OFFSET(CMenuManager, CurrentScreen, 0x0199);
VALIDATE_OFFSET(CMenuManager, MissionPack, 0x019C);
VALIDATE_OFFSET(CMenuManager, MouseButtonJustClicked, 0x1B1C);
VALIDATE_OFFSET(CMenuManager, MenuIsAbleToQuit, 0x1B24);
VALIDATE_OFFSET(CMenuManager, key_pressed, 0x1B2C);
VALIDATE_OFFSET(CMenuManager, oldMousePosX, 0x1B34);
VALIDATE_OFFSET(CMenuManager, CurrentHelperMessage, 0x1B54);
VALIDATE_OFFSET(CMenuManager, TimeToStopPadShaking, 0x1B58);

// The one instance in the locked build (0xC1DE40, .bss).
extern CMenuManager FrontEndMenuManager;
