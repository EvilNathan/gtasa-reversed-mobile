#pragma once

#include "Cheat.h" // canonical CCheat (reused, not redefined)

// CheatFree — the 12 free functions of the original
// Control/cheat.cpp not yet reversed (ledger
// source_file_dwarf='Control/cheat.cpp', status != reversed),
// reimplemented in CheatFree.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Cheat.cpp already declares the HandleSlot* ten as plain free
// functions (its ProcessWeaponSlotCheats calls them); these
// declarations are the same signatures, so no conflict at
// integration — Cheat.cpp's local declarations can simply be
// replaced by including this header (coordinator's call, not
// done here).

// 0x3C1240, size 8. DWARF return bool (TERAMATI); the body is
// just `mov w0, wzr; ret` — always false in this build, even
// though callers (WidgetList.cpp) branch on it. Quirk kept.
bool IsCheatMenuOpen();

// 0x3C3718, size 620. DWARF decl cheat.cpp:882, return void
// (TERAMATI). Parameter names INFERENSI from use: `condition`
// is strcasecmp'd against the PRINT_HELP_FOREVER_CONDITIONAL_*
// tags, `textKey` is looked up in TheText and shown, `time`
// is forwarded to CHud::SetHelpMessage.
void DebugHelpSystem(const char* condition, const char* textKey,
                     int32 time);

// Weapon-slot cheat list handlers, called by
// CCheat::ProcessWeaponSlotCheats (Cheat.cpp). Each reads the
// selected entry of widget 151 (WIDGET_WEAPON_SLOT_CHEATS,
// TERAMATI offset 0x4B8 into m_pWidgets) and, per entry,
// requests the weapon model(s), loads them and gives the
// weapon to the player. Out-of-range selections (including
// -1) do nothing (TERAMATI unsigned range checks).
void HandleSlotMelee();           // 0x3C486C, size 460
void HandleSlotHandguns();        // 0x3C4A38, size 232
void HandleSlotSubmachineGuns();  // 0x3C4B20, size 232
void HandleSlotShotguns();        // 0x3C4C08, size 232
void HandleSlotAssaultRifles();   // 0x3C4CF0, size 188
void HandleSlotLongRifles();      // 0x3C4DAC, size 188
void HandleSlotThrow();           // 0x3C4E68, size 292
void HandleSlotArtillery();       // 0x3C4F8C, size 280
void HandleSlotEquipment();       // 0x3C50A4, size 352
void HandleSlotOther();           // 0x3C5204, size 352
