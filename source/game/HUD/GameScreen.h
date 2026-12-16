#pragma once

#include "MenuScreen.h" // canonical MenuScreen, CRGBA, CVector2D,
                        // CRect, RwTexture (via Sprite2d.h)

// GameScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:2202 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// data members (TERAMATI: DWARF class DIE carries only
// name/size/decl line — limited DWARF, no inheritance/member
// DIEs; the CharSelectScreen base is TERAMATI from the ctor
// call to CharSelectScreen::CharSelectScreen and the
// _ZTV10GameScreen relocations: Update/Render/GetMenuLeft
// are CharSelectScreen's, the D1 slot is
// SelectScreen::~SelectScreen, the rest SelectScreen's /
// MenuScreen's). Both ledger symbols reimplemented in
// GameScreen.cpp from the arm64 disassembly at
// 0x36334C..0x363560 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - SelectScreen.h / AudioScreen.h (CharSelectScreen) cannot
//   be included here: they pull MobileMenu.h's minimal
//   MenuScreen, which conflicts with the canonical
//   MenuScreen.h. The minimal SelectScreen/CharSelectScreen/
//   OSArray/MobileSetting definitions below duplicate theirs
//   (same layout and vtable order, TERAMATI) on top of the
//   canonical MenuScreen; including this header next to
//   SelectScreen.h/AudioScreen.h/FlowScreen.h is a
//   redefinition until those switch to MenuScreen.h. Do not
//   merge this into MobileMenu.h.
// - SettingsScreen.cpp reaches the ctor through an
//   asm-labelled extern (GameScreenCtor, allocating 0x60)
//   and tests/collision_stubs.cpp carries a weak stub for
//   it; both can point at this header / be dropped on
//   integration. tests/test_settings_screen.cpp has a strong
//   GameScreenCtor double, so it cannot link GameScreen.cpp
//   as-is.
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The destructor is implicit:
//   only D0 exists (SelectScreen::~SelectScreen + operator
//   delete; CharSelectScreen's destructor is implicit in the
//   original too, so curCharTex/newCharTex are NOT destroyed
//   there — quirk, inherited). ~CharSelectScreen is
//   therefore deliberately not declared below, unlike
//   AudioScreen.h's minimal definition, so our D0 matches
//   the original exactly. The implicit destructor emits only
//   the weak D0, matching the ledger.

// OSArray<T> (LIBArray.h:19, size 0x10); duplicate of
// FlowScreen.h/MobileMenu.h, see note above.
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08
};
VALIDATE_SIZE(OSArray<void*>, 0x10);
VALIDATE_OFFSET(OSArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<void*>, dataPtr, 0x8);

// MobileSetting (FrontEnd/MobileSettings.h, DWARF
// enumerators); duplicate of SelectScreen.h, see note above.
// Only the enumerators this TU uses are named by value in
// GameScreen.cpp; the full list keeps the values honest.
enum MobileSetting : int32 {
    MS_Visuals = 0,
    MS_Resolution = 1,
    MS_DrawDistance = 2,
    MS_SteerType = 3,
    MS_Traffic = 4,
    MS_Shadows = 5,
    MS_Targeting = 6,
    MS_CarReflections = 7,
    MS_Accelerometer = 8,
    MS_TouchLayout = 9,
    MS_CamHeight = 10,
    MS_SFXVolume = 11,
    MS_MusicVolume = 12,
    MS_Autotune = 13,
    MS_DefaultStation = 14,
    MS_InvertLook = 15,
    MS_Brightness = 16,
    MS_Language = 17,
    MS_BikeControl = 18,
    MS_HUD = 19,
    MS_SimulationSpeed = 20,
    MS_CinematicCam = 21,
    MS_DebugCam = 22,
    MS_SteerAnalogScale = 23,
    MS_Subtitles = 24,
    MS_JoypadLookX = 25,
    MS_JoypadLookY = 26,
    MS_TweakAnalogLow = 27,
    MS_TweakAnalogLowMax = 28,
    MS_VibrationFeedback = 29,
    MS_FrameLimiter = 30,
    MS_MouseSensitivityX = 31,
    MS_MouseSensitivityY = 32,
    MS_HRTF = 33,
    MS_XBOXControlScheme = 34,
    MS_AutoClimb = 35,
    MS_ReplayKit = 36,
    MS_MAX = 37,
};

// One MobileSettings::settings entry (stride 0x28 TERAMATI);
// only name is read here. Duplicate of SelectScreen.h.
struct MobileSettingsEntry {
    const char* name;            // 0x00
    const char* const* values;   // 0x08
    int32 value;                 // 0x10
    int32 defaultValue;          // 0x14
    int32 min;                   // 0x18
    int32 max;                   // 0x1C
    int32 field20;               // 0x20 (unused in this TU)
    int32 type;                  // 0x24
};
VALIDATE_SIZE(MobileSettingsEntry, 0x28);
VALIDATE_OFFSET(MobileSettingsEntry, values, 0x8);
VALIDATE_OFFSET(MobileSettingsEntry, value, 0x10);
VALIDATE_OFFSET(MobileSettingsEntry, type, 0x24);

extern MobileSettingsEntry MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// SelectScreen (MobileMenu.cpp:1401, size 0x48). Minimal,
// see note above; layout/vtable order from SelectScreen.h.
class SelectScreen : public MenuScreen {
public:
    // MenuSelection (MobileMenu.cpp:1405, size 0x10).
    struct MenuSelection {
        const char* tag; // 0x08

        // Inline in the original (no symbol, TERAMATI).
        MenuSelection(const char* tag_) : tag(tag_) {}
        virtual ~MenuSelection(); // external D2 0x3662A0

        virtual void Render(SelectScreen* screen, CVector2D pos,
                            CVector2D size, float alpha);
        // external 0x3612CC
        virtual float GetTextPercent(); // external 0x3611BC
        virtual CRGBA GetColor();       // external 0x3611C8
        virtual uint16* GetTitle();     // external 0x3611E0
        virtual void HandleInput(SelectScreen* screen,
                                 float dt) = 0; // no base symbol
        virtual void SetDefault(); // external 0x3612C4 (no-op)
        virtual void Deselected(); // external 0x3612C8 (no-op)
    };

    // ActionSelection (MobileMenu.cpp:1448, size 0x20).
    struct ActionSelection : MenuSelection {
        void (*OnSelect)(SelectScreen*, int32); // 0x10
        int32 data;                             // 0x18

        // Inline in the original (no symbol, TERAMATI).
        ActionSelection(const char* tag_,
                        void (*onSelect)(SelectScreen*, int32),
                        int32 data_)
            : MenuSelection(tag_), OnSelect(onSelect), data(data_) {}
        // Implicit destructor (original D0 is just operator
        // delete, TERAMATI).

        float GetTextPercent() override; // external 0x361BA0
        void HandleInput(SelectScreen* screen, float dt) override;
        // external 0x361BA8
    };

    // SettingSelection (MobileMenu.cpp:1467, size 0x28).
    struct SettingSelection : MenuSelection {
        MobileSetting forSetting; // 0x10
        float curMoveReq;         // 0x14
        float sliderX1;           // 0x18
        float sliderX2;           // 0x1C
        bool sliding;             // 0x20

        // Inline in the original (no symbol, TERAMATI): tag is
        // settings[setting].name (MobileSettings::GetName
        // inlined), the rest zeroed.
        SettingSelection(MobileSetting setting)
            : MenuSelection(MobileSettings_settings[setting].name),
              forSetting(setting), curMoveReq(0.0f), sliderX1(0.0f),
              sliderX2(0.0f), sliding(false) {}
        // Implicit destructor (original D0 is just operator
        // delete, TERAMATI).

        void Deselected() override; // external 0x363310
        void Render(SelectScreen* screen, CVector2D pos,
                    CVector2D size, float alpha) override;
        // external 0x361C3C
        void HandleInput(SelectScreen* screen, float dt) override;
        // external 0x361E70
        void SetDefault() override; // external 0x3632E0
    };

protected:
    const char* titleTag;              // 0x18
    OSArray<MenuSelection*> items;     // 0x20
    OSArray<float> selected;           // 0x30
    int32 selectedItem;                // 0x40
    bool renderLastAtBottom;           // 0x44

    virtual float GetMenuLeft();    // external 0x35C4D4, slot 12
    virtual float GetMenuRight();   // external 0x35B8F4, slot 13
    virtual bool LoopSelections();  // external 0x35B94C, slot 14

    // Inline in the original (no symbol, TERAMATI): arrays
    // empty, selectedItem 0, renderLastAtBottom false.
    // Declared here (defined by the test double / inlined at
    // the CharSelectScreen ctor in the locked build) so this
    // TU emits no SelectScreen ctor symbol of its own.
    SelectScreen(const char* tag, bool withBack);
    ~SelectScreen() override; // external D2 0x366B5C, D0 0x35BA14

    void AddItem(MenuSelection* item); // external 0x35B298
    static void OnSocialClub(SelectScreen* screen, int32 data);
    // external 0x3634FC (args unused, TERAMATI)
    static void OnRestoreDefaults(SelectScreen* screen, int32 data);
    // external 0x35B428 (data unused, TERAMATI)

public:
    void Update(float dt) override; // external 0x35BA38, slot 2
    void Render(int) override;      // external 0x35BF40, slot 3

    virtual float GetScrollY();       // external 0x35B954, slot 15
    virtual float GetStartY();        // external 0x35B95C, slot 16
    virtual float GetYSize(int index); // external 0x35B968, slot 17
    virtual float GetEndY();          // external 0x35B9C8, slot 18
    virtual CRect GetScissorRect();   // external 0x35B9D4, slot 19
    virtual bool IsScrolling();       // external 0x35B9E8, slot 20
};
VALIDATE_SIZE(SelectScreen, 0x48);
VALIDATE_SIZE(SelectScreen::MenuSelection, 0x10);
VALIDATE_OFFSET(SelectScreen::MenuSelection, tag, 0x8);
VALIDATE_SIZE(SelectScreen::ActionSelection, 0x20);
VALIDATE_OFFSET(SelectScreen::ActionSelection, OnSelect, 0x10);
VALIDATE_OFFSET(SelectScreen::ActionSelection, data, 0x18);
VALIDATE_SIZE(SelectScreen::SettingSelection, 0x28);
VALIDATE_OFFSET(SelectScreen::SettingSelection, forSetting, 0x10);
VALIDATE_OFFSET(SelectScreen::SettingSelection, curMoveReq, 0x14);
VALIDATE_OFFSET(SelectScreen::SettingSelection, sliderX1, 0x18);
VALIDATE_OFFSET(SelectScreen::SettingSelection, sliderX2, 0x1C);
VALIDATE_OFFSET(SelectScreen::SettingSelection, sliding, 0x20);

// CharSelectScreen (MobileMenu.cpp:1945, size 0x60). Minimal,
// see note above; layout/vtable order from AudioScreen.h.
// No declared destructor (implicit in the original, see note).
class CharSelectScreen : public SelectScreen {
protected:
    RwTexture* curCharTex; // 0x48
    RwTexture* newCharTex; // 0x50
    float charCountdown;   // 0x58
    int32 panelFlip;       // 0x5C

    CharSelectScreen(const char* title, bool withBack);
    // external 0x35B124 (C2 only)
    float GetMenuLeft() override; // external 0x35B8E8

public:
    void Update(float dt) override; // external 0x35B510
    void Render(int) override;      // external 0x35B634
};
VALIDATE_SIZE(CharSelectScreen, 0x60);

class GameScreen : public CharSelectScreen {
public:
    GameScreen(); // 0x36334C (C2 only)
    // Implicit destructor: D0 0x36353C only in the locked
    // build (SelectScreen::~SelectScreen + operator delete;
    // vtable D1 slot is SelectScreen::~SelectScreen).
};
VALIDATE_SIZE(GameScreen, 0x60);

// Inherited protected members this class relies on: validate
// through a derived shell.
struct GameScreenLayoutCheck : GameScreen {
    static void Check() {
        VALIDATE_OFFSET(GameScreenLayoutCheck, titleTag, 0x18);
        VALIDATE_OFFSET(GameScreenLayoutCheck, items, 0x20);
        VALIDATE_OFFSET(GameScreenLayoutCheck, selected, 0x30);
        VALIDATE_OFFSET(GameScreenLayoutCheck, selectedItem, 0x40);
        VALIDATE_OFFSET(GameScreenLayoutCheck, renderLastAtBottom,
                        0x44);
        VALIDATE_OFFSET(GameScreenLayoutCheck, curCharTex, 0x48);
        VALIDATE_OFFSET(GameScreenLayoutCheck, newCharTex, 0x50);
        VALIDATE_OFFSET(GameScreenLayoutCheck, charCountdown, 0x58);
        VALIDATE_OFFSET(GameScreenLayoutCheck, panelFlip, 0x5C);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
