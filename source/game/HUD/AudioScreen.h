#pragma once

#include "SelectScreen.h" // SelectScreen, MenuScreen (minimal),
                          // MobileSettingsEntry, gMobileMenu,
                          // CRGBA, CVector2D, RwTexture

// AudioScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3107 (DWARF; no separate header in
// the original), size 0x60, public CharSelectScreen, no own
// members. All 11 ledger symbols reimplemented in
// AudioScreen.cpp from the arm64 disassembly at
// 0x363768..0x364710 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - CharSelectScreen below is the minimal declaration this TU
//   needs (layout/vtable order TERAMATI from DWARF and the
//   _ZTV11AudioScreen relocations); the class itself (5 ledger
//   symbols) is not reversed yet. Its worker should take over
//   this definition. GetCharTex is declared in DWARF but has
//   no symbol in the locked build (inlined, TERAMATI), so it
//   is not declared here. The declared ~CharSelectScreen is
//   the key function, so this TU does not emit its vtable;
//   AudioScreen's implicit destructor therefore calls
//   CharSelectScreen::~CharSelectScreen where the original
//   D0 calls SelectScreen::~SelectScreen directly (the
//   CharSelectScreen destructor is implicit there).
// - MenuScreen (via MobileMenu.h) is the minimal declaration;
//   it conflicts with the canonical MenuScreen.h, so
//   DrawSprite/DrawQuad are reached via asm-labelled externs
//   in the .cpp (same as SelectScreen.cpp /
//   KeyboardControlsScreen.cpp). Drop them once MobileMenu.h
//   includes MenuScreen.h.
// - The ctors have only C2 in the locked build; the compiler
//   here also emits C1 aliases, and RadioSelection gains a D1
//   alias next to its ledger D2/D0. AudioScreen's implicit
//   destructor emits only the weak D0, matching the ledger.

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// CharSelectScreen (MobileMenu.cpp:1945, size 0x60). Minimal,
// see note above.
class CharSelectScreen : public SelectScreen {
protected:
    RwTexture* curCharTex; // 0x48
    RwTexture* newCharTex; // 0x50
    float charCountdown;   // 0x58
    int32 panelFlip;       // 0x5C

    CharSelectScreen(const char* title, bool withBack);
    // external 0x35B124 (C2 only)
    virtual float GetMenuLeft() override; // external 0x35B8E8

public:
    ~CharSelectScreen() override;        // external, D0 0x35B9F0
    void Update(float dt) override;      // external 0x35B510
    void Render(int) override;           // external 0x35B634
};
VALIDATE_SIZE(CharSelectScreen, 0x60);

class AudioScreen : public CharSelectScreen {
public:
    // RadioSelection (MobileMenu.cpp:3109, size 0x98).
    struct RadioSelection : SettingSelection {
        RwTexture* radioTex[12]; // 0x28 (last entry nullptr)
        CVector2D ul;            // 0x88
        CVector2D lr;            // 0x90

        RadioSelection();  // 0x36396C (C2 only)
        ~RadioSelection() override; // D2 0x363BD8, D0 0x363CC4

        void Render(SelectScreen* screen, CVector2D pos,
                    CVector2D size, float alpha) override;
        // 0x363CE8 (alpha unused, TERAMATI)
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x364664
    };

    AudioScreen(); // 0x363768 (C2 only)
    // Implicit destructor: D0 0x363B24 only in the locked
    // build (vtable D1 slot is SelectScreen::~SelectScreen).

    void Update(float dt) override; // 0x363B48, tail-calls base
    void Render(int) override;      // 0x363B4C, tail-calls base
    void OnBack() override;         // 0x363B50
    static void OnRestoreDefaults(SelectScreen* screen,
                                  int32 data); // 0x363AF8
};
VALIDATE_SIZE(AudioScreen, 0x60);
VALIDATE_SIZE(AudioScreen::RadioSelection, 0x98);
VALIDATE_OFFSET(AudioScreen::RadioSelection, radioTex, 0x28);
VALIDATE_OFFSET(AudioScreen::RadioSelection, ul, 0x88);
VALIDATE_OFFSET(AudioScreen::RadioSelection, lr, 0x90);
// Protected CharSelectScreen members: validate through a
// derived shell.
struct AudioScreenLayoutCheck : AudioScreen {
    static void Check() {
        VALIDATE_OFFSET(AudioScreenLayoutCheck, curCharTex, 0x48);
        VALIDATE_OFFSET(AudioScreenLayoutCheck, newCharTex, 0x50);
        VALIDATE_OFFSET(AudioScreenLayoutCheck, charCountdown,
                        0x58);
        VALIDATE_OFFSET(AudioScreenLayoutCheck, panelFlip, 0x5C);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
