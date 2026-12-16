#pragma once

#include "MobileMenuFree.h"  // SCSetCurrentLangauge, MobileMenu,
                             // gMobileMenu (via MobileMenu.h)
#include "MobileSettings.h"  // MobileSettings::settings, MS_*

// MobileMenuImplFree — free functions of original
// FrontEnd/MobileMenuImpl.cpp. All 20 ledger symbols of that
// file not yet reversed (16 unmapped + 3 wrapper-known +
// Menu_PauseGame hooked-in-samptest) reimplemented in
// MobileMenuImplFree.cpp from the arm64 disassembly at
// 0x367A40..0x368714 (locked SHA-256 12527bfd...).
// MobileMenu::InitGameVars (0x367A34, same original file) is
// already reversed in MobileMenu.cpp and not repeated here.
// Menu_ShowMissionRetry/Menu_ShowNag/Menu_SwitchOffToGame sit
// between these addresses but belong to other original files
// per the ledger DWARF source, so they are not in this batch.
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - LoadScreen.h declares Menu_PopulateSaves/CachePlayerControls
//   as externals; including it next to this header is fine
//   (same signatures), but its declarations should be replaced
//   by this header. The asm-labelled Menu_* externs in
//   MobileMenu.cpp, MainMenuScreen.cpp, LoadScreen.cpp,
//   StartGameScreen.cpp, DeleteScreen.cpp, FlowScreen.cpp,
//   LanguageScreen.cpp, SettingsScreen.cpp, AudioScreen.cpp,
//   SelectScreen.cpp, Pad.cpp, Game.cpp, MenuManager.cpp,
//   Osw.cpp, MainFree.h (ProcessShaderCache) and
//   MobileMenuFree.cpp (Menu_DrawLoadScreen/Menu_RetryMission)
//   can likewise use these declarations.
// - MenuManager.h (CMenuManager/FrontEndMenuManager), Pad.h
//   (CPad), Camera.h (CCamera/TheCamera), Radar.h, Font.h,
//   TouchInterface.h, WidgetHelpText.h, HID.h,
//   MousePointerStateHelper.h and Vehicle.h cannot be included
//   in this TU: they redefine CVector2D/CRGBA/CRect/CSprite2d
//   from Renderer/Sprite2d.h (via MobileMenu.h). The .cpp
//   reaches those classes through asm-labelled externs with
//   the exact original mangling and TERAMATI offsets
//   (FrontEndMenuManager.m_PrefsLanguage +0x48,
//   CPad.DisablePlayerControls +0x110, m_pWidgets[162]).
// - File-statics SETTINGS_VERSION_NUM (const int 8, DWARF) and
//   oldDisablePlayerControls (UInt16, DWARF) are defined in
//   the .cpp with asm labels carrying the original _ZL
//   mangling but global binding (repo convention, cf.
//   MobileMenuFree.cpp). Names are exact; binding differs
//   from the locked build.

// Globals owned elsewhere (DWARF types/addresses TERAMATI).
extern int32 AllowMissionReplay; // 0xD2D608, win/GameState.cpp
extern uint32 gGameState;        // 0xD3D640, win/osw.cpp
extern int32 skipFrame;          // 0xBC287C, Core/Main.cpp

void SettingsBeforeStartingGame(); // 0x367A40
void SendLanguageToSC();           // 0x367B20
void Menu_ApplyLanguage();         // 0x367BA0
void Menu_ApplyAudioSettings();    // 0x367C70
void Menu_SaveSettings();          // 0x367CC4
void Menu_LoadSettings();          // 0x367DA0
void CachePlayerControls();        // 0x367EEC
void RestorePlayerControls();      // 0x367F10
void Menu_SwitchOnFromGame();      // 0x367F3C
// Second argument is never read (TERAMATI quirk).
void Menu_DrawLoadScreen(bool lastOne, int32 unused); // 0x367FC0
void Menu_RetryMission();          // 0x367FF4
bool Menu_LoadSlot(int32 slot);    // 0x368084
void ProcessShaderCache();         // 0x368158
void Menu_NewGame();               // 0x3683E4
void Menu_PauseGame(bool pause);   // 0x3683F4
void Menu_Resume();                // 0x368400
// Argument is never read (TERAMATI quirk).
bool Menu_IsPlayingGame(bool unused); // 0x36844C
bool Menu_DeleteSlot(int32 slot);  // 0x368464
void Menu_ClearSlots();            // 0x36847C
// Argument is never read (TERAMATI quirk).
void Menu_PopulateSaves(bool unused); // 0x3684F0
