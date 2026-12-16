#pragma once

#include "SelectScreen.h" // MobileSetting enum (canonical HUD
                          // declaration), MobileSettingsEntry,
                          // Types via MobileMenu.h

// MobileSettings — FrontEnd/MobileSettings.h:61 in the original
// (DWARF, byte_size 0x01, all-static class). All 7 ledger
// MobileSettings symbols reimplemented in MobileSettings.cpp
// from the arm64 disassembly at 0x36A984..0x36AE4C of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Layout/names/signatures are
// DWARF of the locked build (TERAMATI) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// NOTE (integration/dedupe, coordinator):
// - MobileSetting is reused from SelectScreen.h, not redefined
//   here. Its enumerators match DWARF exactly (MS_Visuals=0 ..
//   MS_ReplayKit=36, MS_MAX=37, TERAMATI).
// - SelectScreen.h's MobileSettingsEntry is the minimal
//   placeholder for the nested Setting below (its own note
//   says this worker should take it over): same size/offsets,
//   but field20 is int32 there vs visible bool + 3 pad bytes
//   here, type is int32 vs MobileSettingType, and values is
//   const char* const* vs const char** (DWARF). Its extern
//   MobileSettings_settings[] asm-labels the same symbol as
//   MobileSettings::settings; replace the placeholder and the
//   extern with this header on integration. Pad.cpp, Cam.cpp
//   and others likewise declare settings as raw storage.
// - DWARF also declares inline-only methods with no symbol in
//   the locked build (Setting::Toggle/Set/GetValueName and
//   Get/GetMin/GetMax/SetDefault/GetNumSettings/IsVisible/
//   Toggle/Set/GetName/GetValueName/IsValid/GetType,
//   TERAMATI); they are not declared here, their exact inlined
//   bodies are BELUM TERBUKTI from this TU alone.

// MobileSettings.h:54 (DWARF, TERAMATI).
enum MobileSettingType : int32 {
    MST_Toggle = 0,
    MST_Range = 1,
};

class MobileSettings {
public:
    // MobileSettings.h:84 (DWARF, TERAMATI).
    enum TargetingMode : int32 {
        TM_LOCK_ON = 0,
        TM_FREE_AIM = 1,
        TM_MAX = 2,
    };

    // MobileSettings.h:108 (DWARF, size 0x28, TERAMATI).
    struct Setting {
        const char* name;    // 0x00
        const char** values; // 0x08
        int32 value;         // 0x10
        int32 defaultValue;  // 0x14
        int32 min;           // 0x18
        int32 max;           // 0x1C
        bool visible;        // 0x20
        uint8 pad21[3];      // 0x21 (never written, TERAMATI)
        MobileSettingType type; // 0x24
    };

    static Setting settings[MS_MAX]; // 0x8BEB38, 37 * 0x28
    static bool loaded;              // 0x8BF100

    static void Initialize();       // 0x36A984
    static int32 GetMaxResWidth();  // 0x36AC24, int in DWARF
    // u_native (unsigned long long) handle, DWARF TERAMATI.
    static void SaveToFile(unsigned long long file); // 0x36AC28
    static void SetRendererDefaults();               // 0x36AC88
    static void LoadFromFile(unsigned long long file); // 0x36AD40
    static bool IsFreeAimMode(); // 0x36ADF4
    static bool IsLockOnMode();  // 0x36AE30
};
VALIDATE_SIZE(MobileSettings, 0x1);
VALIDATE_SIZE(MobileSettings::Setting, 0x28);
VALIDATE_OFFSET(MobileSettings::Setting, name, 0x00);
VALIDATE_OFFSET(MobileSettings::Setting, values, 0x08);
VALIDATE_OFFSET(MobileSettings::Setting, value, 0x10);
VALIDATE_OFFSET(MobileSettings::Setting, defaultValue, 0x14);
VALIDATE_OFFSET(MobileSettings::Setting, min, 0x18);
VALIDATE_OFFSET(MobileSettings::Setting, max, 0x1C);
VALIDATE_OFFSET(MobileSettings::Setting, visible, 0x20);
VALIDATE_OFFSET(MobileSettings::Setting, type, 0x24);
