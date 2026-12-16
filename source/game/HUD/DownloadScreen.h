#pragma once

#include "LoadScreen.h" // YesNoScreen + ConfirmationScreen
                        // (minimal, defined there),
                        // CharSelectScreen (minimal, via
                        // AudioScreen.h), SelectScreen,
                        // MenuScreen (minimal via
                        // MobileMenu.h), gMobileMenu, CRGBA,
                        // CVector2D

// DownloadScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:3631 (DWARF; no separate header in
// the original), size 0x68, public CharSelectScreen. All 6
// ledger DownloadScreen symbols reimplemented in
// DownloadScreen.cpp from the arm64 disassembly at
// 0x357C94..0x366F14 (locked SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - LoadScreen.h is included to reuse its minimal YesNoScreen
//   (Render pushes one on a download error); that chain also
//   brings the minimal CharSelectScreen from AudioScreen.h
//   and the minimal MenuScreen from MobileMenu.h, which
//   conflicts with the canonical MenuScreen.h, so
//   DrawTextDirect/DrawSlider are reached via asm-labelled
//   externs in the .cpp (same as SelectScreen.cpp /
//   AudioScreen.cpp). Drop them once MobileMenu.h includes
//   MenuScreen.h. CharSelectScreen/YesNoScreen are not
//   reversed yet; their workers should take over those
//   definitions. As in AudioScreen/LoadScreen, the implicit
//   destructor here calls CharSelectScreen::~CharSelectScreen
//   where the original D0 (0x366C0C) calls
//   SelectScreen::~SelectScreen directly (the
//   CharSelectScreen destructor is implicit there; vtable D1
//   slot is SelectScreen::~SelectScreen).
// - MobileMenu.cpp still reaches this class through raw
//   storage (DownloadScreenRaw, 0x68 bytes, + asm-labelled
//   ctor) and UpdateDownload writes curPercent at +0x60 with
//   no bounds check; replace those with this header.
// - SetPercentage is declared in DWARF (MobileMenu.cpp:3642)
//   but has no symbol in the locked build (inlined at call
//   sites, TERAMATI), so it is inline here; its body is
//   INFERENSI from the +0x60 write in
//   MobileMenu::UpdateDownload.
// - The ctor has only C2 in the locked build; the compiler
//   here also emits a C1 alias. The implicit destructor
//   emits only the weak D0, matching the ledger.
// - Member access below is widened to protected where the
//   original is private (DWARF shows no accessibility for
//   the two members); layout and mangling are unaffected.
// - downloadFileSt below is the minimal declaration this TU
//   needs (MobileMenu.cpp:122, DWARF); the worker reversing
//   the free download functions in MobileMenu.cpp should
//   take it over.

// downloadFileSt (MobileMenu.cpp:122, size 0x18, DWARF).
struct downloadFileSt {
    char* name;             // 0x00
    uint32 size;            // 0x08
    bool isDownloaded;      // 0x0C
    int32 percentDownloaded; // 0x10
};
VALIDATE_SIZE(downloadFileSt, 0x18);
VALIDATE_OFFSET(downloadFileSt, name, 0x0);
VALIDATE_OFFSET(downloadFileSt, size, 0x8);
VALIDATE_OFFSET(downloadFileSt, isDownloaded, 0xC);
VALIDATE_OFFSET(downloadFileSt, percentDownloaded, 0x10);

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class DownloadScreen : public CharSelectScreen {
protected:
    int32 curPercent;    // 0x60
    int32 askedForRetry; // 0x64 (int, not bool, DWARF)

public:
    DownloadScreen(); // 0x357C94 (C2 only)
    // Implicit destructor: D0 0x366C0C only in the locked
    // build (see header note).

    // Inline in the original (no symbol, TERAMATI).
    void SetPercentage(int32 percent) { curPercent = percent; }

    // Static in the original (no this in DWARF, stored as a
    // YesNoScreen void (*)(void*) callback with this screen
    // as the data pointer, TERAMATI).
    static void RetryDownload(void* data);  // 0x366ED0
    static void CancelDownload(void* data); // 0x366F00, arg unused

    void Render(int arg) override; // 0x366C30, slot 3
    void OnBack() override;        // 0x366EBC, slot 9
};
VALIDATE_SIZE(DownloadScreen, 0x68);
// Protected members: validate through a derived shell.
struct DownloadScreenLayoutCheck : DownloadScreen {
    static void Check() {
        VALIDATE_OFFSET(DownloadScreenLayoutCheck, curPercent,
                        0x60);
        VALIDATE_OFFSET(DownloadScreenLayoutCheck, askedForRetry,
                        0x64);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
