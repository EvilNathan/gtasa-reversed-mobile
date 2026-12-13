#pragma once

#include "MobileMenu.h" // MenuScreen, OSArray, gMobileMenu, CRGBA,
                        // CVector2D, CRect (via Sprite2d.h)

// SelectScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:1401 (DWARF; no separate header in the
// original), size 0x48, public MenuScreen. All 31 ledger
// SelectScreen symbols reimplemented in SelectScreen.cpp from
// the arm64 disassembly at 0x35B298..0x366C0C (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MobileMenu.cpp still reaches this class through raw storage
//   (SelectScreenRaw/MenuSelectionRaw + asm-labelled AddItem);
//   replace those with this header. Its SelectScreenRaw is
//   0x68 bytes, larger than the real 0x48 (TERAMATI) — the
//   allocation size there must shrink or stay a deliberate
//   over-allocation. tests/test_mobile_menu.cpp weak/strong
//   stubs for AddItem and the ActionSelection vtable must go
//   once SelectScreen.cpp is linked there.
// - MenuScreen (MobileMenu.h) is the minimal declaration from
//   the MobileMenu batch; DrawTextDirect/DrawSlider are not
//   declared on it yet, so SelectScreen.cpp reaches them via
//   asm-labelled externs. The MenuScreen worker should add
//   them (TextAlign enum included) and drop those externs.
// - MobileSetting/MobileSettingsEntry below are the minimal
//   declarations this TU needs (entry stride 0x28 TERAMATI);
//   the MobileSettings worker should take them over. Pad.cpp,
//   Cam.cpp and others declare MobileSettings::settings as raw
//   storage; same symbol, dedupe on integration.
// - GxtChar alias duplicates Font.h/Stats.h; including those
//   next to this header is a redefinition until deduped.
// - Constructors (SelectScreen/MenuSelection/ActionSelection/
//   SettingSelection), RemoveAllItems, OnTelemetrySend and
//   GetSelectedItem are declared in DWARF but have no symbol
//   in the locked build (inlined at call sites, TERAMATI), so
//   the ctors are inline here and the rest are not declared.
//   MenuSelection has no vtable in the locked build and
//   HandleInput has no base symbol: it is pure virtual here
//   (INFERENSI), which makes our TU emit a MenuSelection
//   vtable the original does not have (BELUM TERBUKTI why).

using GxtChar = uint16;

// MobileSetting (FrontEnd/MobileSettings.h, DWARF enumerators).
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

// One MobileSettings::settings entry (stride 0x28 TERAMATI).
// Field names are INFERENSI from use; offsets are TERAMATI.
// type: 0 = choice list (values[value - min] is a GXT tag),
//       1 = slider (value within [min, max]).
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
VALIDATE_OFFSET(MobileSettingsEntry, defaultValue, 0x14);
VALIDATE_OFFSET(MobileSettingsEntry, min, 0x18);
VALIDATE_OFFSET(MobileSettingsEntry, max, 0x1C);
VALIDATE_OFFSET(MobileSettingsEntry, type, 0x24);

extern MobileSettingsEntry MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class SelectScreen : public MenuScreen {
public:
    // MenuSelection (MobileMenu.cpp:1405, size 0x10).
    struct MenuSelection {
        const char* tag; // 0x08

        // Inline in the original (no symbol, TERAMATI).
        MenuSelection(const char* tag_) : tag(tag_) {}
        virtual ~MenuSelection(); // D2 0x3662A0

        virtual void Render(SelectScreen* screen, CVector2D pos,
                            CVector2D size, float alpha); // 0x3612CC
        virtual float GetTextPercent();                   // 0x3611BC
        virtual CRGBA GetColor();                         // 0x3611C8
        virtual GxtChar* GetTitle();                      // 0x3611E0
        virtual void HandleInput(SelectScreen* screen,
                                 float dt) = 0; // no base symbol
        virtual void SetDefault();   // 0x3612C4 (no-op)
        virtual void Deselected();   // 0x3612C8 (no-op)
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
        // Implicit dtor: D0 0x361B9C is just operator delete
        // (base D2 is empty), TERAMATI.

        float GetTextPercent() override; // 0x361BA0
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x361BA8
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
        // Implicit dtor: D0 0x361C38 is just operator delete.

        void Deselected() override; // 0x363310
        void Render(SelectScreen* screen, CVector2D pos,
                    CVector2D size, float alpha) override; // 0x361C3C
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x361E70 (+ out-of-line chunk at 0x3622E4)
        void SetDefault() override; // 0x3632E0
    };

protected:
    const char* titleTag;              // 0x18
    OSArray<MenuSelection*> items;     // 0x20
    OSArray<float> selected;           // 0x30
    int32 selectedItem;                // 0x40
    bool renderLastAtBottom;           // 0x44

    virtual float GetMenuLeft();    // 0x35C4D4, vtable slot 12
    virtual float GetMenuRight();   // 0x35B8F4, slot 13
    virtual bool LoopSelections();  // 0x35B94C, slot 14

    // Inline in the original (no symbol, TERAMATI): arrays
    // empty, selectedItem 0, renderLastAtBottom false.
    SelectScreen(const char* tag, bool withBack)
        : MenuScreen(withBack), titleTag(tag), items{0, 0, nullptr},
          selected{0, 0, nullptr}, selectedItem(0),
          renderLastAtBottom(false) {}
    ~SelectScreen() override; // D2 0x366B5C, D0 0x35BA14

    void AddItem(MenuSelection* item); // 0x35B298
    static void OnSocialClub(SelectScreen* screen, int32 data);
    // 0x3634FC (args unused, TERAMATI)
    static void OnRestoreDefaults(SelectScreen* screen, int32 data);
    // 0x35B428 (data unused, TERAMATI)

public:
    void Update(float dt) override; // 0x35BA38, slot 2
    void Render(int) override;      // 0x35BF40, slot 3 (arg unused)

    virtual float GetScrollY();       // 0x35B954, slot 15
    virtual float GetStartY();        // 0x35B95C, slot 16
    virtual float GetYSize(int index); // 0x35B968, slot 17
    virtual float GetEndY();          // 0x35B9C8, slot 18
    virtual CRect GetScissorRect();   // 0x35B9D4, slot 19
    virtual bool IsScrolling();       // 0x35B9E8, slot 20
};

VALIDATE_SIZE(SelectScreen, 0x48);
// Protected members: validate through a derived shell.
struct SelectScreenLayoutCheck : SelectScreen {
    static void Check() {
        VALIDATE_OFFSET(SelectScreenLayoutCheck, titleTag, 0x18);
        VALIDATE_OFFSET(SelectScreenLayoutCheck, items, 0x20);
        VALIDATE_OFFSET(SelectScreenLayoutCheck, selected, 0x30);
        VALIDATE_OFFSET(SelectScreenLayoutCheck, selectedItem, 0x40);
        VALIDATE_OFFSET(SelectScreenLayoutCheck, renderLastAtBottom,
                        0x44);
    }
};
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

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
