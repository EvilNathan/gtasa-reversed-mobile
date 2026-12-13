#pragma once

#include "../Renderer/Sprite2d.h" // CSprite2d, CRGBA, CRect

// CLoadingScreen — original FrontEnd/loadingscreen.h:24 (DWARF),
// size 0x01: every member and method is static, there is no
// instance layout (so no VALIDATE_OFFSET applies). All 19 ledger
// CLoadingScreen symbols reimplemented in LoadingScreen.cpp from
// the arm64 disassembly at 0x51FF50..0x520EC4 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - Core/Streaming.cpp, Core/FileLoader.cpp,
//   Core/GenericGameStorage.cpp, Core/Game.cpp and
//   ModelInfo/VehicleModelInfo.cpp reach this class through
//   asm-labelled externs; Audio/AudioEngine.cpp and
//   Scripts/TheScripts.cpp carry minimal local CLoadingScreen
//   declarations; Core/Stats.cpp/Core/Game.cpp declare m_bActive
//   as bool8/uint8 (it is volatile bool in DWARF). Replace all
//   with this header. tests/collision_stubs.cpp weak-stubs
//   Pause/Continue/DisplayPCScreen/NewChunkLoaded/Shutdown and
//   m_bActive; the strong definitions here win.
// - LoadingScreen.cpp reaches CTxdStore, TextureDatabaseRuntime,
//   CFileMgr, CHudColours, CAudioEngine and CWidget through
//   asm-labelled externs instead of including their headers
//   (Hud.h/Widget.h would redefine CRGBA/CRect/CSprite2d next to
//   Sprite2d.h); swap to the real headers once deduped.
// - CRGBA's default ctor/dtor (Sprite2d.h) have no strong
//   definition in the repo yet; this TU only needs the dtor
//   (temporaries), currently covered by weak collision_stubs.
// - GxtChar/bool8/Bool aliases duplicate Font.h/Stats.h and
//   others; including those next to this header is a
//   redefinition until deduped.
// - IsActive/IsPaused/Paused/Pump are declared in DWARF
//   (loadingscreen.h:30/31/36/53) but have no symbol in the
//   locked build (inlined at call sites, TERAMATI). The first
//   three are inline here (bodies INFERENSI, trivial getters);
//   Pump's body is BELUM TERBUKTI, so it is only declared.

using GxtChar = uint16;
using bool8 = uint8;  // DWARF typedef, mangling 'h'
using Bool = uint32;  // DWARF typedef, mangling 'j'

class CLoadingScreen {
public:
    // Statics in DWARF declaration order; addresses TERAMATI via
    // nm. .data initial values read from the locked build:
    // m_currDisplayedSplash=-1, m_numChunksLoaded=-1,
    // m_nChunksToLoad=140, m_chunkBarAppeared=-1; the rest BSS.
    static volatile bool m_bActive;        // 0xC20ED8
    static volatile bool m_bWantToPause;   // 0xC20ED9
    static volatile bool m_bPaused;        // 0xC20EDA
    static volatile bool m_bForceShutdown; // 0xC20EDB
    static CSprite2d m_aSplashes[2];       // 0xC20EE0
    static int32 m_currDisplayedSplash;    // 0x886B48
    static bool m_bFading;                 // 0xC20EF0
    static bool m_bLegalScreen;            // 0xC20EF1
    static bool m_bFadeInNextSplashFromBlack;  // 0xC20EF2
    static bool m_bFadeOutCurrSplashToBlack;   // 0xC20EF3
    static uint8 m_FadeAlpha;              // 0xC20EF4
    static float m_StartFadeTime;          // 0xC20EF8
    static float m_ClockTimeOnPause;       // 0xC20EFC
    static float m_PauseTime;              // 0xC20F00
    static float m_PercentLoaded;          // 0xC20F04
    static float m_TimeStartedLoading;     // 0xC20F08
    static float m_TimeBarAppeared;        // 0xC20F0C
    static GxtChar m_LoadingGxtMsg1[80];   // 0xC20F10
    static GxtChar m_LoadingGxtMsg2[80];   // 0xC20FB0
    static char m_PopUpMessage[10];        // 0xC21050
    static volatile bool m_bSignalDelete;  // 0xC2105A
    static bool m_bReadyToDelete;          // 0xC2105B
    static int m_numChunksLoaded;          // 0x886B4C
    static int m_nChunksToLoad;            // 0x886B50
    static int m_chunkBarAppeared;         // 0x886B54
    static float m_timeSinceLastScreen;    // 0xC2105C

    // Loads the "loadscs" TXD and picks a random splash
    // (mobilesc<splashOrder[1]>) into m_aSplashes[1], clearing
    // m_aSplashes[0]. Quirk: with use_splash_id set it only
    // writes "nvidia" (id==1) or "aex" into a dead local buffer
    // and loads no texture at all.
    static void LoadSplashes(bool8 use_splash_id, uint8 id); // 0x51FFC0
    static bool IsActive() { return m_bActive; }   // inlined, INFERENSI
    static bool IsPaused() { return m_bPaused; }   // inlined, INFERENSI
    // No-op when already active. Quirk: bLegalScreen is never
    // stored (m_bLegalScreen untouched). dont_reload skips
    // LoadSplashes(0, 0).
    static void Init(bool bLegalScreen, bool dont_reload); // 0x51FF50
    // Quirk: the bool argument is ignored.
    static void Shutdown(bool);                    // 0x520208
    static bool Paused() { return m_bPaused; }     // inlined, INFERENSI
    static void Pause();                           // 0x520288 (empty)
    static void Continue();                        // 0x52028C
    static void SetLoadingBarMsg(const char* pMsg,
                                 const char* pMsg2); // 0x520AB4
    // strcpy into the 10-byte m_PopUpMessage, unchecked (quirk).
    static void DisplayMessage(const char* pMsg);  // 0x520A9C
    static void DisplayNextSplash();               // 0x520A14
    static void RenderSplash();                    // 0x5203FC
    static void NewChunkLoaded();                  // 0x520304
    static void Pump(); // declared only, no symbol (see header note)
    // AddTo ? num : num + 140.
    static void SetChunksToLoad(int num, bool AddTo); // 0x520718
    static void DoPCTitleFadeIn();                 // 0x5205EC
    // Quirk: leaves m_bFading set and m_FadeAlpha at 5.
    static void DoPCTitleFadeOut();                // 0x52067C
    static void DoPCScreenChange(Bool bLastOne, Bool change); // 0x520734
    static void DisplayPCScreen();                 // 0x520370
    static void RenderLoadingBar();                // 0x520870
    static void Update();                          // 0x520B18
    static void StartFading();                     // 0x520E68
    // RsTimer()/1000, minus m_PauseTime unless the argument
    // (name BELUM TERBUKTI) is true.
    static float GetClockTime(bool);               // 0x5201C0
};
VALIDATE_SIZE(CLoadingScreen, 0x1);
