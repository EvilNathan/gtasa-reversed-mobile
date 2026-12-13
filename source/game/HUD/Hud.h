#pragma once

#include "../../core/Types.h"
#include "../Renderer/Sprite2d.h" // CRGBA, CRect, CSprite2d (canonical)

// CHud — FrontEnd/hud.cpp in the original (DWARF hud.h:131,
// byte_size 1, all-static; Initialise lives in Core/Init_overlay.cpp
// at 0x55C1C8). All 28 ledger CHud symbols reimplemented in Hud.cpp
// from the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device A/B test).
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes/enum values are DWARF
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. bool8 in
// DWARF is uint8 here (same ABI/mangling); plain bool stays bool;
// GxtChar is uint16 (mangles as 't', spelled uint16 to avoid a
// second GxtChar alias next to HUD/Font.h).
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA/CRect/CSprite2d come from Renderer/Sprite2d.h; do not
//   include HUD/Font.h, HUD/Radar.h, HUD/MenuManager.h,
//   HUD/Widget.h or HUD/TouchInterface.h next to this header
//   until their minimal copies are deduped (pre-existing
//   conflict, not widened here). CFont/CRadar/CHudColours and
//   other not-yet-integrated classes are reached from Hud.cpp
//   through asm-labelled externals with the original mangled
//   names, so no second class definition is introduced.
// - DWARF declares CHud()/~CHud() (hud.h:200-201) and the static
//   m_ClockState (hud.h:185) but none of them has a symbol in
//   the locked build/ledger; they are declared, not defined
//   (BELUM TERBUKTI where that storage lives).

// DWARF hud.h:123, size 4 (TERAMATI).
enum DRAW_FADE_STATE {
    DS_WANTED = 0,
    DS_ENERGY_LOST = 1,
    DS_DISPLAY_SCORE = 2,
    DS_WEAPON = 3,
};

// Enumerator names/values DWARF (TERAMATI); the enum type name
// itself is INFERENSI. States are stored in plain int32 statics.
enum HudZoneState {
    ZONE_OFF = 0,
    ZONE_ON = 1,
    ZONE_FADEIN = 2,
    ZONE_FADEOUT = 3,
    ZONE_FADEOUT_NEW_WAITING = 4,
    ZONE_FORCE_ON = 5,
};

class CHud {
public:
    static uint16* m_pZoneName;        // 0xC1FA48
    static uint16* m_pLastZoneName;    // 0xC1FA50
    static uint16* m_ZoneToPrint;      // 0xC1FA58
    static uint16 m_Message[400];      // 0xC1FA60
    static uint16 m_BigMessage[8][128];// 0xC1FD80
    static int32 m_ZoneNameTimer;      // 0xC20D80
    static int32 m_ZoneFadeTimer;      // 0xC20D84
    static int32 m_ZoneState;          // 0xC20D88
    static bool m_Wants_To_Draw_Hud;   // 0xC20D8C
    static bool m_Wants_To_Draw_3dMarkers; // 0xC20D8D
    static uint8 bDrawingVitalStats;   // 0xC20D8E (bool8)
    static uint16* m_pVehicleName;     // 0xC20D90
    static uint16* m_pLastVehicleName; // 0xC20D98
    static int32 m_VehicleNameTimer;   // 0xC20DA0
    static int32 m_VehicleFadeTimer;   // 0xC20DA4
    static int32 m_VehicleState;       // 0xC20DA8
    static uint16* m_pVehicleNameToPrint; // 0xC20DB0
    static int32 m_LastTimeEnergyLost; // 0xC20DB8
    static int32 m_EnergyLostTimer;    // 0xC20DBC
    static int32 m_EnergyLostFadeTimer;// 0xC20DC0
    static int32 m_EnergyLostState;    // 0xC20DC4
    static int32 m_LastDisplayScore;   // 0xC20DC8
    static int32 m_DisplayScoreTimer;  // 0xC20DCC
    static int32 m_DisplayScoreFadeTimer; // 0xC20DD0
    static int32 m_DisplayScoreState;  // 0xC20DD4
    static int32 m_LastWanted;         // 0xC20DD8
    static int32 m_WantedTimer;        // 0xC20DDC
    static int32 m_WantedFadeTimer;    // 0xC20DE0
    static int32 m_WantedState;        // 0xC20DE4
    static int32 m_LastWeapon;         // 0xC20DE8
    static int32 m_WeaponTimer;        // 0xC20DEC
    static int32 m_WeaponFadeTimer;    // 0xC20DF0
    static int32 m_WeaponState;        // 0xC20DF4
    static int32 m_ClockState;         // DWARF only, no symbol
    static uint32 m_LastBreathTime;    // 0xC20DF8
    static CSprite2d Sprites[6];       // 0xC1FA18
    static int16 m_ItemToFlash;        // 0xC1FA10
    static uint8 bScriptDontDisplayRadar;      // 0xC20DFC (bool8)
    static uint8 bScriptForceDisplayWithCounters; // 0xC20DFD
    static uint8 bScriptDontDisplayVehicleName;   // 0xC20DFE
    static uint8 bScriptDontDisplayAreaName;      // 0xC20DFF

    CHud();  // DWARF only, no symbol
    ~CHud(); // DWARF only, no symbol

    static void Initialise();   // 0x55C1C8
    static void Shutdown();     // 0x51BEE4
    static void ReInitialise(); // 0x51BF40
    static void GetRidOfAllHudMessages(uint8 arg); // 0x51C194
    // arg name INFERENSI: nonzero spares big-message slots 1
    // and 4 from clearing (TERAMATI behaviour).
    static void Draw();         // 0x51F6F0
    static void DrawAfterFade();// 0x51F9B0
    static void ResetWastedText(); // 0x51C670
    // Second arg is RwBool in DWARF (int ABI); return is the
    // fade alpha 0..255 (TERAMATI).
    static float DrawFadeState(DRAW_FADE_STATE which, int forceOn);
    // 0x51FBC0
    static void SetZoneName(uint16* name, uint8 force); // 0x51C3A4
    // force name INFERENSI (bypasses the currArea/state gate).
    static void SetHelpMessage(char const* key, uint16* text,
                               bool unused, bool queueFlag,
                               bool addToBrief, uint32 time);
    // 0x51C3E0; param names INFERENSI: `unused` is never read,
    // queueFlag goes to CWidgetHelpText::AddMessageToQueue,
    // addToBrief gates CMessages::AddToPreviousBriefArray
    // (all TERAMATI behaviour).
    static void SetHelpMessageStatUpdate(uint8 increase,
                                         uint16 statId,
                                         float value1, float value2);
    // 0x51C488; names INFERENSI ('+' when increase, else '-').
    static void SetVehicleName(uint16* name); // 0x51C518
    static void SetMessage(uint16* text);     // 0x51C528
    static void SetBigMessage(uint16* text, uint16 slot); // 0x51C574
    static float GetYPosBasedOnHealth(uint8 player, float y,
                                      int8 amount); // 0x51C358
    static void DrawCrossHairs();       // 0x51C694
    static void DrawAreaName();         // 0x51D568
    static void DrawVehicleName();      // 0x51DB48
    static void DrawMissionTimers();    // 0x51DF8C
    static void DrawVitalStats();       // 0x51CFCC
    static void DrawRadar();            // 0x51CFF0
    static void DrawHelpText();         // 0x51DFF0
    static void DrawScriptText(uint8 beforeFade); // 0x51E02C
    static void DrawSubtitles();        // 0x51E21C
    static void DrawSuccessFailedMessage(); // 0x51E6C0
    static void DrawBustedWastedMessage();  // 0x51EAD8
    static void DrawOddJobMessage(uint8 beforeFade); // 0x51ED38
    static void DrawMissionTitle();     // 0x51F438
};
VALIDATE_SIZE(CHud, 0x1);
