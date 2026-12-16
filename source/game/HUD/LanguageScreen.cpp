// LanguageScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 3257). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - ForceGermanBuild is read twice in the ctor, not cached:
//   French/Italian are added only when it is clear, then
//   English/German are always added, and Spanish/Japenese/
//   Russian are added only when it is still clear on the
//   second read. A German build therefore offers exactly
//   English + German.
// - Every item is an ActionSelection with data 0; the
//   callbacks ignore both arguments, write the language
//   value into settings[MS_Language].value, call
//   OS_ServiceAppCommand("SetLocale", <code>) ignoring its
//   result, then tail-call Menu_ApplyLanguage().
// - Language values are not in menu order: English 0,
//   French 1, German 2, Italian 3, Spanish 4, Russian 5,
//   Japenese 6.
#include "LanguageScreen.h"

namespace {
extern "C" {
int32 OS_ServiceAppCommand(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_"); // 0x333150
void Menu_ApplyLanguage() asm("_Z18Menu_ApplyLanguagev"); // 0x367BA0
} // extern "C"

void SetLanguage(int32 value, const char* locale) {
    MobileSettings_settings[MS_Language].value = value;
    OS_ServiceAppCommand("SetLocale", locale);
    Menu_ApplyLanguage();
}
} // namespace

extern bool ForceGermanBuild; // 0xD2D634 (bool, DWARF)

// 0x364710
LanguageScreen::LanguageScreen() : CharSelectScreen("FEH_LAN", true) {
    AddItem(new ActionSelection("FEL_ENG", &English, 0));
    if (!ForceGermanBuild) {
        AddItem(new ActionSelection("FEL_FRE", &French, 0));
        AddItem(new ActionSelection("FEL_ITA", &Italian, 0));
    }
    AddItem(new ActionSelection("FEL_GER", &German, 0));
    if (ForceGermanBuild)
        return;
    AddItem(new ActionSelection("FEL_SPA", &Spanish, 0));
    AddItem(new ActionSelection("FEL_JPN", &Japenese, 0));
    AddItem(new ActionSelection("FEL_RUS", &Russian, 0));
}

// 0x3648F4 — args unused (TERAMATI).
void LanguageScreen::English(SelectScreen*, int32) {
    SetLanguage(0, "en");
}

// 0x364958 — args unused (TERAMATI).
void LanguageScreen::French(SelectScreen*, int32) {
    SetLanguage(1, "fr");
}

// 0x36498C — args unused (TERAMATI).
void LanguageScreen::Italian(SelectScreen*, int32) {
    SetLanguage(3, "it");
}

// 0x3649C0 — args unused (TERAMATI).
void LanguageScreen::German(SelectScreen*, int32) {
    SetLanguage(2, "de");
}

// 0x3649F4 — args unused (TERAMATI).
void LanguageScreen::Spanish(SelectScreen*, int32) {
    SetLanguage(4, "es");
}

// 0x364924 — args unused (TERAMATI).
void LanguageScreen::Japenese(SelectScreen*, int32) {
    SetLanguage(6, "ja");
}

// 0x364A28 — args unused (TERAMATI).
void LanguageScreen::Russian(SelectScreen*, int32) {
    SetLanguage(5, "ru");
}
