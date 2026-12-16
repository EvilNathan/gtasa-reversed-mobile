#pragma once

#include "LoadScreen.h" // SaveSelectScreen + SaveSelection,
                        // ConfirmationScreen, YesNoScreen
                        // (minimal there), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), gMobileMenu, CRGBA,
                        // GxtChar, Menu_PopulateSaves,
                        // CachePlayerControls

// DeleteScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3591 (DWARF; no separate header in
// the original), size 0x60, public SaveSelectScreen, no own
// data members. All 4 ledger DeleteScreen symbols
// reimplemented in DeleteScreen.cpp from the arm64
// disassembly at 0x366810..0x3669E8 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// Layout (TERAMATI): DeleteScreen 0x60 = SaveSelectScreen
// exactly; DeleteScreenSelection (MobileMenu.cpp:3593) 0x18
// = SaveSelection exactly (slotNum int32 at 0x10, autosave
// bool at 0x14, always false here). The vtables confirm the
// inheritance: DeleteScreen's Render/IsSaveLoadDeleteScreen
// slots are SaveSelectScreen's, the selection's
// GetColor/GetTitle slots are SaveSelection's.
//
// NOTE (integration/dedupe, coordinator):
// - MenuScreen.h is the canonical MenuScreen definition, but
//   it cannot be included here: it conflicts with the minimal
//   MenuScreen MobileMenu.h still carries (reached via
//   LoadScreen.h/AudioScreen.h/SelectScreen.h), same as
//   SaveSelectScreen.h. Drop this chain once MobileMenu.h
//   includes MenuScreen.h.
// - SaveSelectScreen/ConfirmationScreen/YesNoScreen are the
//   minimal declarations LoadScreen.h carries; moving the
//   SaveSelectScreen definition into SaveSelectScreen.h is a
//   coordinator dedupe step.
// - The ctors have no symbol in the locked build (inlined at
//   the StartGameScreen::OnDeleteGame call site, TERAMATI),
//   so they are inline here.
// - Because SaveSelectScreen::~SaveSelectScreen is declared
//   (not implicit as in the original), DeleteScreen's
//   implicit deleting destructor calls it where the original
//   D0 (0x366810) calls SelectScreen::~SelectScreen
//   directly; likewise DeleteScreenSelection's D0 (0x366834)
//   is a bare operator delete in the original, ours also
//   runs the (empty) MenuSelection destructor. Vtable D1
//   slots in the original are SelectScreen::~SelectScreen /
//   SelectScreen::MenuSelection::~MenuSelection (TERAMATI).
//   DeleteScreen has no out-of-line member of its own, so
//   our TU does not emit its vtable (weak, emitted where the
//   inline ctor is used); the selection vtable is emitted
//   here via HandleInput, its key function.

// Externals the inline ctor reads (bound here, as in
// SaveScreen.h): GameToSKip 0x8BE758, UseCloudSaves 0x85DDF8
// (bool8 in the original; any non-zero byte counts).
extern int32 GameToSKip asm("GameToSKip");
extern uint8 UseCloudSaves asm("UseCloudSaves");

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class DeleteScreen : public SaveSelectScreen {
public:
    // DeleteScreenSelection (MobileMenu.cpp:3593, size 0x18).
    struct DeleteScreenSelection : SaveSelection {
        // Inline in the original (no symbol, TERAMATI):
        // autosave is always false, tag "" via SaveSelection.
        DeleteScreenSelection(int32 slotNum_)
            : SaveSelection(false, slotNum_) {}
        // Implicit destructor: D0 0x366834 only in the locked
        // build (bare operator delete, see header note).

        // Static in the original (stored as a YesNoScreen
        // void (*)(void*) callback): deletes the data
        // selection's slot, then repopulates the save list
        // only on success (TERAMATI).
        static void ConfirmDelete(void* data); // 0x3669C0

        void HandleInput(SelectScreen* screen, float dt) override;
        // 0x366838 (both arguments unused, TERAMATI)
    };

    // Inline in the original (no symbol, TERAMATI from
    // StartGameScreen::OnDeleteGame): title FES_DEL, then
    // slots 0..(8-GameToSKip-1), all non-autosave (unlike
    // LoadScreen there is no autosave item), skipping the
    // cloud slots 6/7 ((i|1)==7) while UseCloudSaves is set
    // so cloud saves cannot be deleted here. GameToSKip is
    // re-read on every iteration; > 7 adds no items, a
    // negative value creates slot numbers past ms_Slots[9],
    // which HandleInput then indexes unchecked (quirk kept).
    DeleteScreen() : SaveSelectScreen("FES_DEL") {
        for (int32 i = 0; i < 8 - GameToSKip; i++) {
            if ((i | 1) == 7 && UseCloudSaves != 0)
                continue;
            AddItem(new DeleteScreenSelection(i));
        }
    }
    // Implicit destructor: D0 0x366810 only in the locked
    // build (see header note).
};
VALIDATE_SIZE(DeleteScreen, 0x60);
VALIDATE_SIZE(DeleteScreen::DeleteScreenSelection, 0x18);
VALIDATE_OFFSET(DeleteScreen::DeleteScreenSelection, slotNum,
                0x10);
VALIDATE_OFFSET(DeleteScreen::DeleteScreenSelection, autosave,
                0x14);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
