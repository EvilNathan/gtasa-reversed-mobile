#pragma once

#include "AudioScreen.h" // CharSelectScreen (minimal, defined
                         // there), SelectScreen, MenuScreen
                         // (minimal via MobileMenu.h),
                         // gMobileMenu, CRGBA, CVector2D

// LoadScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3512 (DWARF; no separate header in
// the original), size 0x60, public SaveSelectScreen, no own
// data members. All 7 ledger LoadScreen symbols reimplemented
// in LoadScreen.cpp from the arm64 disassembly at
// 0x366140..0x366810 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MenuScreen.h (canonical) and LoadingScreen.h cannot be
//   included here: MenuScreen.h's MenuScreen conflicts with
//   the minimal one MobileMenu.h still carries (reached via
//   AudioScreen.h/SelectScreen.h), and LoadingScreen.h's
//   GxtChar/bool8 aliases duplicate SelectScreen.h/MobileMenu.h.
//   CLoadingScreen is unrelated to this class anyway.
// - SaveSelectScreen, ConfirmationScreen, YesNoScreen and
//   OkScreen below are the minimal declarations this TU needs
//   (layout/vtable order TERAMATI from DWARF and the vtable
//   relocations); those classes are not reversed yet and their
//   workers should take over these definitions. Their ctors
//   (and SaveSelection's / LoadScreenSelection's) have no
//   symbol in the locked build (inlined at call sites,
//   TERAMATI), so they are inline here. The declared
//   destructors/Render overrides are the key functions, so
//   this TU does not emit their vtables.
// - Because SaveSelectScreen::~SaveSelectScreen is declared
//   (not implicit as in the original), LoadScreen's implicit
//   deleting destructor calls it where the original D0
//   (0x36624C) calls SelectScreen::~SelectScreen directly;
//   same for YesNoScreen/OkScreen vs ConfirmationScreen.
//   LoadScreenSelection's D0 (0x3662A4) is a bare operator
//   delete in the original; ours also runs the (empty)
//   MenuSelection destructor. Vtable D1 slots in the original
//   are SelectScreen::~SelectScreen /
//   SelectScreen::MenuSelection::~MenuSelection (TERAMATI).
// - LoadScreenSelection::LoadDone(void*) is declared in DWARF
//   (MobileMenu.cpp:3520) but has no symbol in the locked
//   build and nothing here references it, so it is not
//   declared; its body is BELUM TERBUKTI.
// - Member access below is widened to protected where the
//   original is private (DWARF shows no accessibility for the
//   YesNo/Ok members); layout and mangling are unaffected.

void Menu_PopulateSaves(bool); // external 0x3684F0
void CachePlayerControls();    // external 0x367EEC

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// SaveSelectScreen (MobileMenu.cpp:3342, size 0x60). Minimal,
// see note above.
class SaveSelectScreen : public CharSelectScreen {
public:
    // SaveSelection (MobileMenu.cpp:3344, size 0x18).
    struct SaveSelection : MenuSelection {
        int32 slotNum; // 0x10
        bool autosave; // 0x14

        // Inline in the original (no symbol, TERAMATI): the
        // MenuSelection tag is the empty string.
        SaveSelection(bool autosave_, int32 slotNum_)
            : MenuSelection(""), slotNum(slotNum_),
              autosave(autosave_) {}
        // Implicit destructor (no symbol, TERAMATI).

        CRGBA GetColor() override;   // external 0x3662A8
        GxtChar* GetTitle() override; // external 0x3662F8
        // GetSaveName is declared in DWARF but has no symbol
        // (inlined in GetTitle, INFERENSI); not declared here.
    };

    // Inline in the original (no symbol, TERAMATI from the
    // LoadScreen/SaveScreen constructions): withBack is always
    // true and the save list is populated here.
    SaveSelectScreen(const char* title)
        : CharSelectScreen(title, true) {
        Menu_PopulateSaves(false);
    }
    ~SaveSelectScreen() override; // external, D0 0x36627C
    void Render(int) override;    // external 0x366270
    bool IsSaveLoadDeleteScreen() override; // external 0x366274
};
VALIDATE_SIZE(SaveSelectScreen, 0x60);
VALIDATE_SIZE(SaveSelectScreen::SaveSelection, 0x18);
VALIDATE_OFFSET(SaveSelectScreen::SaveSelection, slotNum, 0x10);
VALIDATE_OFFSET(SaveSelectScreen::SaveSelection, autosave, 0x14);

// ConfirmationScreen (MobileMenu.cpp:2058, size 0x68).
// Minimal, see note above.
class ConfirmationScreen : public CharSelectScreen {
protected:
    const char* subtitle; // 0x60

    // Inline in the original (no symbol, TERAMATI).
    ConfirmationScreen(const char* title, const char* subtitle_,
                       bool withBack)
        : CharSelectScreen(title, withBack), subtitle(subtitle_) {}

public:
    ~ConfirmationScreen() override; // implicit in the
    // original (no symbol); empty definition in
    // ConfirmationScreen.cpp -- key function, see there
    void Render(int) override;      // external 0x367544
    float GetStartY() override;     // external 0x367538
};
VALIDATE_SIZE(ConfirmationScreen, 0x68);

// YesNoScreen (MobileMenu.cpp:2077, size 0x80). Minimal.
class YesNoScreen : public ConfirmationScreen {
protected:
    void (*yesFunc)(void*); // 0x68
    void* yesData;          // 0x70
    void (*noFunc)(void*);  // 0x78

    static void NoFunc(SelectScreen* screen, int32 data);
    // external 0x367660
    static void YesFunc(SelectScreen* screen, int32 data);
    // external 0x3676DC

public:
    // Inline in the original (no symbol, TERAMATI): caches the
    // player controls, then adds FEM_NO before FEM_YES.
    YesNoScreen(const char* title, const char* subtitle_,
                void (*yesFunc_)(void*), void* yesData_,
                void (*noFunc_)(void*), bool withBack)
        : ConfirmationScreen(title, subtitle_, withBack),
          yesFunc(yesFunc_), yesData(yesData_), noFunc(noFunc_) {
        CachePlayerControls();
        AddItem(new ActionSelection("FEM_NO", NoFunc, 0));
        AddItem(new ActionSelection("FEM_YES", YesFunc, 0));
    }
    ~YesNoScreen() override; // external, D0 0x36774C
    void Render(int) override; // external 0x367770
};
VALIDATE_SIZE(YesNoScreen, 0x80);

// OkScreen (MobileMenu.cpp:2143, size 0x78). Minimal.
class OkScreen : public ConfirmationScreen {
protected:
    void (*okFunc)(void*); // 0x68
    void* okData;          // 0x70

    static void OkFunc(SelectScreen* screen, int32 data);
    // external 0x3679A0

public:
    // Inline in the original (no symbol, TERAMATI): withBack
    // is always true; no CachePlayerControls call (unlike
    // YesNoScreen).
    OkScreen(const char* title, const char* subtitle_,
             void (*okFunc_)(void*), void* okData_)
        : ConfirmationScreen(title, subtitle_, true),
          okFunc(okFunc_), okData(okData_) {
        AddItem(new ActionSelection("FEM_OK", OkFunc, 0));
    }
    ~OkScreen() override; // external, D0 0x367A10
    // Render is ConfirmationScreen's (TERAMATI vtable slot).
};
VALIDATE_SIZE(OkScreen, 0x78);

// Protected members of the minimal bases: validate through
// derived shells.
struct ConfirmationScreenLayoutCheck : ConfirmationScreen {
    static void Check() {
        VALIDATE_OFFSET(ConfirmationScreenLayoutCheck, subtitle,
                        0x60);
    }
};
struct YesNoScreenLayoutCheck : YesNoScreen {
    static void Check() {
        VALIDATE_OFFSET(YesNoScreenLayoutCheck, yesFunc, 0x68);
        VALIDATE_OFFSET(YesNoScreenLayoutCheck, yesData, 0x70);
        VALIDATE_OFFSET(YesNoScreenLayoutCheck, noFunc, 0x78);
    }
};
struct OkScreenLayoutCheck : OkScreen {
    static void Check() {
        VALIDATE_OFFSET(OkScreenLayoutCheck, okFunc, 0x68);
        VALIDATE_OFFSET(OkScreenLayoutCheck, okData, 0x70);
    }
};

class LoadScreen : public SaveSelectScreen {
public:
    // LoadScreenSelection (MobileMenu.cpp:3514, size 0x18).
    struct LoadScreenSelection : SaveSelection {
        bool shouldConfirm; // 0x15

        // Inline in the original (no symbol, TERAMATI).
        LoadScreenSelection(bool autosave_, bool shouldConfirm_,
                            int32 slotNum_)
            : SaveSelection(autosave_, slotNum_),
              shouldConfirm(shouldConfirm_) {}
        // Implicit destructor: D0 0x3662A4 only in the locked
        // build (bare operator delete, see header note).

        // Static in the original (no this in DWARF, stored as
        // a YesNoScreen void (*)(void*) callback): tail-calls
        // Load() on the data pointer, so ConfirmLoad(this)
        // loads this selection (TERAMATI).
        static void ConfirmLoad(void* data); // 0x366694
        // Static, empty body (0x36680C): stored as the
        // OkScreen callback with nullptr data, so it is
        // called with nullptr and does nothing (quirk kept).
        static void LoadFailed(void* data); // 0x36680C

        void Load(); // 0x366698
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x3664F4 (both arguments unused, TERAMATI)
    };

    LoadScreen(bool shouldConfirm); // 0x366140 (C2 only)
    // Implicit destructor: D0 0x36624C only in the locked
    // build (see header note).
};
VALIDATE_SIZE(LoadScreen, 0x60);
VALIDATE_SIZE(LoadScreen::LoadScreenSelection, 0x18);
VALIDATE_OFFSET(LoadScreen::LoadScreenSelection, shouldConfirm,
                0x15);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
