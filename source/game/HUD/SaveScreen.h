#pragma once

#include "LoadScreen.h" // SaveSelectScreen, ConfirmationScreen,
                        // YesNoScreen, OkScreen (minimal there),
                        // SelectScreen, gMobileMenu

// SaveScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3410 (DWARF; no separate header in
// the original), size 0x68, public SaveSelectScreen, one own
// member. All 7 ledger SaveScreen symbols reimplemented in
// SaveScreen.cpp from the arm64 disassembly at
// 0x366F14..0x367308 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - SaveSelectScreen/ConfirmationScreen/YesNoScreen/OkScreen
//   are the minimal declarations in LoadScreen.h; CloudWaitScreen
//   below is the minimal declaration this TU needs (layout
//   TERAMATI, member names INFERENSI); that class is not
//   reversed yet and its worker should take over this
//   definition. Its ctor has no symbol in the locked build
//   (inlined at the Save() call site, TERAMATI), so it is
//   inline here; the declared destructor/Render are the key
//   functions, so this TU does not emit its vtable.
// - SaveScreen's ctor and SaveScreenSelection's ctor likewise
//   have no symbol (inlined in MobileMenu::InitForSave,
//   TERAMATI), so both are inline here.
// - Because SaveSelectScreen::~SaveSelectScreen is declared
//   (not implicit as in the original), SaveScreen's implicit
//   deleting destructor calls it where the original D0
//   (0x366F14) calls SelectScreen::~SelectScreen directly.
//   SaveScreenSelection's D0 (0x366F38) is a bare operator
//   delete in the original; ours also runs the (empty)
//   MenuSelection destructor. Vtable D1 slots in the original
//   are SelectScreen::~SelectScreen /
//   SelectScreen::MenuSelection::~MenuSelection (TERAMATI).
// - deferredSelection is only zeroed by the ctor in the
//   functions reversed here; who sets/reads it (presumably
//   the cloud-save flow) is BELUM TERBUKTI from this TU.
// - OS_TimeAccurate is declared here for CloudWaitScreen's
//   inline ctor; Timer.h declares the same symbol.

double OS_TimeAccurate(); // external 0x31FA84
// external 0x8BE758; bound here because the inline ctor reads it
extern int32 GameToSKip asm("GameToSKip");

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// CloudWaitScreen (MobileMenu.cpp:2167, size 0x80). Minimal,
// see note above. Member names INFERENSI; offsets TERAMATI
// from the inlined ctor in Save().
class CloudWaitScreen : public ConfirmationScreen {
protected:
    void (*doneFunc)(void*); // 0x68
    void* doneData;          // 0x70
    double startTime;        // 0x78

public:
    // Inline in the original (no symbol, TERAMATI): withBack
    // is false, no items are added, and startTime is stamped
    // with OS_TimeAccurate() (the call is interleaved with
    // the pending-screen push at the call site).
    CloudWaitScreen(const char* title, const char* subtitle_,
                    void (*doneFunc_)(void*), void* doneData_)
        : ConfirmationScreen(title, subtitle_, false),
          doneFunc(doneFunc_), doneData(doneData_),
          startTime(OS_TimeAccurate()) {}
    ~CloudWaitScreen() override; // external, D0 0x367308
    void Render(int) override;   // external 0x36732C
};
VALIDATE_SIZE(CloudWaitScreen, 0x80);
struct CloudWaitScreenLayoutCheck : CloudWaitScreen {
    static void Check() {
        VALIDATE_OFFSET(CloudWaitScreenLayoutCheck, doneFunc, 0x68);
        VALIDATE_OFFSET(CloudWaitScreenLayoutCheck, doneData, 0x70);
        VALIDATE_OFFSET(CloudWaitScreenLayoutCheck, startTime, 0x78);
    }
};

class SaveScreen : public SaveSelectScreen {
public:
    // SaveScreenSelection (MobileMenu.cpp:3412, size 0x20).
    struct SaveScreenSelection : SaveSelection {
        SaveScreen& ownerScreen; // 0x18

        // Inline in the original (no symbol, TERAMATI).
        SaveScreenSelection(SaveScreen& owner, bool autosave_,
                            int32 slotNum_)
            : SaveSelection(autosave_, slotNum_),
              ownerScreen(owner) {}
        // Implicit destructor: D0 0x366F38 only in the locked
        // build (bare operator delete, see header note).

        // Static in the original (no this in DWARF, stored as
        // a YesNoScreen void (*)(void*) callback): tail-calls
        // Save() on the data pointer, so ConfirmSave(this)
        // saves this selection (TERAMATI).
        static void ConfirmSave(void* data); // 0x3670FC
        // Static (0x3672B4): the data pointer is ignored; if
        // the screen stack holds at least 2 entries the
        // second-from-top screen is re-pointed at the top
        // (SetPreviousScreen), then the top screen is removed
        // via MobileMenu::RemoveTopScreen(false, false).
        static void SaveDone(void* data); // 0x3672B4
        // Static, empty body (0x367304): registered as the
        // OkScreen callback with nullptr data (quirk kept).
        static void SaveFailed(void* data); // 0x367304

        void Save(); // 0x367100
        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x366F3C (both arguments unused, TERAMATI)
    };

    SaveScreenSelection* deferredSelection; // 0x60 (public, DWARF)

    // Inline in the original (no symbol, TERAMATI from
    // MobileMenu::InitForSave): title FET_SG, deferredSelection
    // nullptr, then slots 0..(8-GameToSKip-1), all non-autosave
    // (unlike LoadScreen there is no autosave item).
    // GameToSKip is re-read on every iteration; > 7 adds no
    // items, a negative value creates slot numbers past
    // ms_Slots[9] (quirk kept).
    SaveScreen()
        : SaveSelectScreen("FET_SG"), deferredSelection(nullptr) {
        for (int32 i = 0; i < 8 - GameToSKip; i++)
            AddItem(new SaveScreenSelection(*this, false, i));
    }
    // Implicit destructor: D0 0x366F14 only in the locked
    // build (see header note).
};
VALIDATE_SIZE(SaveScreen, 0x68);
VALIDATE_OFFSET(SaveScreen, deferredSelection, 0x60);
VALIDATE_SIZE(SaveScreen::SaveScreenSelection, 0x20);
VALIDATE_OFFSET(SaveScreen::SaveScreenSelection, ownerScreen, 0x18);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
