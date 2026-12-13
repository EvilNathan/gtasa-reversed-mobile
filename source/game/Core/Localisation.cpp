// CLocalisation — reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfd...), disassembly 0x4D7784..0x4D7954. Status: reversed,
// NOT verified on device.
//
// Every getter normalises to 0/1 (cmp + cset in the original), so a
// flag byte of e.g. 0xFF still reads back as 1 (TERAMATI).

#include "Localisation.h"

// CMenuManager FrontEndMenuManager (0xC1DE40, already reversed in
// HUD/MenuManager.cpp) reached as raw storage like Font.cpp does:
// Metric() reads only the int8 m_PrefsLanguage byte at +0x48
// (offset TERAMATI here and in MenuManager.h; the field name and
// LANGUAGE enum, 0 = English, are from that header's DWARF).
extern uint8 FrontEndMenuManagerRaw[] asm("FrontEndMenuManager");

bool8 CLocalisation::frenchGame;
bool8 CLocalisation::germanGame;
bool8 CLocalisation::nastyGame;

// 0x4D7784. Identical body to SetNormalGame (TERAMATI).
void CLocalisation::Initialise() {
    nastyGame = 1;
    germanGame = 0;
    frenchGame = 0;
}

// 0x4D77B0
void CLocalisation::SetNormalGame() {
    nastyGame = 1;
    frenchGame = 0;
    germanGame = 0;
}

// 0x4D77DC. Quirk (TERAMATI): frenchGame and nastyGame both end up
// 1 — the French game keeps the "nasty" content enabled, unlike
// the German one.
void CLocalisation::SetFrenchGame() {
    frenchGame = 1;
    germanGame = 0;
    nastyGame = 1;
}

// 0x4D7808
void CLocalisation::SetGermanGame() {
    germanGame = 1;
    frenchGame = 0;
    nastyGame = 0;
}

// 0x4D7834
bool8 CLocalisation::GermanGame() { return germanGame != 0; }

// 0x4D784C
bool8 CLocalisation::FrenchGame() { return frenchGame != 0; }

// 0x4D7864. Quirk (TERAMATI): metric iff m_PrefsLanguage != 0,
// i.e. any non-English language (including a negative byte).
bool8 CLocalisation::Metric() { return FrontEndMenuManagerRaw[0x48] != 0; }

// 0x4D787C. Constant 1 in this build (TERAMATI).
bool8 CLocalisation::Blood() { return 1; }

// 0x4D7884. Constant 1 in this build (TERAMATI).
bool8 CLocalisation::Porn() { return 1; }

// 0x4D788C. The only getter keyed on germanGame, inverted.
bool8 CLocalisation::ScreamsFromKills() { return germanGame == 0; }

// 0x4D78A4. Constant 1 in this build (TERAMATI).
bool8 CLocalisation::Prostitutes() { return 1; }

// 0x4D78AC
bool8 CLocalisation::KickingWhenDown() { return nastyGame != 0; }

// 0x4D78C4
bool8 CLocalisation::ShootLimbs() { return nastyGame != 0; }

// 0x4D78DC
bool8 CLocalisation::KnockDownPeds() { return nastyGame != 0; }

// 0x4D78F4
bool8 CLocalisation::KillFrenzy() { return nastyGame != 0; }

// 0x4D790C
bool8 CLocalisation::StealFromDeadPed() { return nastyGame != 0; }

// 0x4D7924
bool8 CLocalisation::KillPeds() { return nastyGame != 0; }

// 0x4D793C
bool8 CLocalisation::PedsOnFire() { return nastyGame != 0; }
