#include "MobileSettings.h"

#include <cstdint>

// MobileSettings, reversed from libGTASA.so arm64
// 0x36A984..0x36AE4C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. The static tables below are the
// original TU data (MobileSettings.cpp:12-148, DWARF) read
// back from .data.rel.ro + relocations at 0x85DF30..0x85E720
// (TERAMATI): defaultName/defaultValues/setupValues are
// unmangled globals in the binary, the value-name arrays are
// TU-static.

namespace msextern { // external symbols, original mangled names
int32 OS_SystemChip() asm("_Z13OS_SystemChipv");     // 0x32154C
int32 OS_SystemForm() asm("_Z13OS_SystemFormv");     // 0x32155C
int32 OS_SystemDevice() asm("_Z15OS_SystemDevicev"); // 0x32156C
// int return here (GetMaxResWidth DWARF); some other TUs
// declare uint32 for the same symbol (conflict, coordinator).
int32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv"); // 0x31E0B8
int32 OS_FileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i"); // 0x31C190
// CFileMgr::Write (reversed in Core/FileMgr.cpp; its header
// is not included to keep this TU's include chain HUD-only).
int32 CFileMgr_Write(unsigned long long file, char* buf, int32 size)
    asm("_ZN8CFileMgr5WriteEyPci"); // 0x4D2CB4
// CGameLogic::IsCoopGameGoingOn (reversed in Core/GameLogic.cpp).
bool IsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv"); // 0x3CE920
// bool[16] in DWARF (RQCapability index); other TUs declare
// uint8[] for the same symbol (conflict, coordinator).
extern bool RQCaps[] asm("RQCaps"); // 0x896130
} // namespace msextern

MobileSettings::Setting MobileSettings::settings[MS_MAX];
bool MobileSettings::loaded;

// Value-name arrays (TU-static in the original, TERAMATI).
// Every array ends with an empty-string entry, not nullptr.
static const char* visualSettings[5] = {"MOB_VS0", "MOB_VS1", "MOB_VS2",
                                 "MOB_VS3", ""};
static const char* steerTypes[4] = {"FET_ALG", "FET_DIG", "FET_FLI", ""};
static const char* trafficModes[4] = {"FEG_CLA", "FEG_LIG", "FEG_HEA", ""};
static const char* shadowSettings[4] = {"FEM_OFF", "FEG_CLA", "MOB_SHA",
                                 ""};
static const char* targeting[3] = {"MOB_LOCK", "MOB_FREE", ""};
static const char* carReflections[5] = {"FEM_OFF", "CRF_LV1", "CRF_LV2",
                                 "CRF_LV3", ""};
static const char* accelerometer[4] = {"FEM_OFF", "FEG_LIG", "FEG_HEA",
                                ""};
static const char* touchlayout[3] = {"MOB_CLA", "MOB_ADA", ""};
static const char* cameraheight[3] = {"MOB_LOW", "MOB_HIG", ""};
static const char* offOn[3] = {"FEM_OFF", "FEM_ON", ""};
static const char* radioStations[13] = {
    "FEA_R0", "FEA_R1", "FEA_R2",  "FEA_R3",  "FEA_R4",
    "FEA_R5", "FEA_R6", "FEA_R7",  "FEA_R8",  "FEA_R9",
    "FEA_R10", "FEA_NON", ""};
static const char* languages[9] = {"FEL_ENG", "FEL_FRE", "FEL_GER",
                            "FEL_ITA", "FEL_SPA", "FEL_RUS",
                            "FEL_JPN", "FEL_KOR", ""};
static const char* XBOXControlSchemes[3] = {"MOB_STD", "MOB_ORG", ""};

// SettingSetup (MobileSettings.cpp:21, DWARF size 0x28).
struct SettingSetup {
    int32 defValue;          // 0x00
    int32 min;               // 0x04
    int32 max;               // 0x08
    MobileSettingType type;  // 0x0C
    const char* name;        // 0x10
    const char** values;     // 0x18
    bool forceDefault;       // 0x20
    uint8 pad21[7];          // 0x21
};
VALIDATE_SIZE(SettingSetup, 0x28);
VALIDATE_OFFSET(SettingSetup, name, 0x10);
VALIDATE_OFFSET(SettingSetup, values, 0x18);
VALIDATE_OFFSET(SettingSetup, forceDefault, 0x20);

// Unmangled globals in the original (TERAMATI). All 37
// forceDefault bytes are false in the locked build, and
// Initialize never reads the field (quirk); only LoadFromFile
// does.
extern "C" {
const char* defaultName = "FM_MC10"; // 0x85DF30
const char* defaultValues[5] = {"FM_MC10", "FM_MC10", "FM_MC10",
                                "FM_MC10", "FM_MC10"}; // 0x85DF38
SettingSetup setupValues[MS_MAX] = { // 0x85E158
    {1, 0, 3, MST_Toggle, "MOB_VS", visualSettings, false, {}},
    {65, 0, 100, MST_Range, "MOB_RES", nullptr, false, {}},
    {70, 0, 100, MST_Range, "MOB_DD", nullptr, false, {}},
    {0, 0, 2, MST_Toggle, "FEC_STE", steerTypes, false, {}},
    {2, 0, 2, MST_Toggle, "MOB_TRA", trafficModes, false, {}},
    {1, 0, 2, MST_Toggle, "MOB_SH", shadowSettings, false, {}},
    {0, 0, 1, MST_Toggle, "MOB_TAR", targeting, false, {}},
    {1, 0, 3, MST_Toggle, "CAR_REF", carReflections, false, {}},
    {0, 0, 2, MST_Toggle, "MOB_ACC", accelerometer, false, {}},
    {0, 0, 1, MST_Toggle, "FEC_TOU", touchlayout, false, {}},
    {1, 0, 1, MST_Toggle, "MOB_CAM", cameraheight, false, {}},
    {80, 0, 100, MST_Range, "FEA_SFX", nullptr, false, {}},
    {80, 0, 100, MST_Range, "FEA_MUS", nullptr, false, {}},
    {1, 0, 1, MST_Toggle, "FEA_ART", offOn, false, {}},
    {1, 1, 12, MST_Toggle, "FEA_RSS", radioStations, false, {}},
    {0, 0, 1, MST_Toggle, "FEC_ILU", offOn, false, {}},
    {60, 0, 100, MST_Range, "FED_BRI", nullptr, false, {}},
    {0, 0, 7, MST_Toggle, "FEH_LAN", languages, false, {}},
    {0, 0, 1, MST_Toggle, "MOB_BIK", offOn, false, {}},
    {1, 0, 1, MST_Toggle, "MOB_HUD", offOn, false, {}},
    {100, 0, 100, MST_Range, "MOB_SIM", nullptr, false, {}},
    {0, 0, 1, MST_Toggle, "MOB_CIN", offOn, false, {}},
    {0, 0, 1, MST_Toggle, "MOB_DEB", offOn, false, {}},
    {27, 20, 45, MST_Range, "MOB_ANA", nullptr, false, {}},
    {1, 0, 1, MST_Toggle, "MOB_SUB", offOn, false, {}},
    {50, 0, 100, MST_Range, "MOB_JYX", nullptr, false, {}},
    {50, 0, 100, MST_Range, "MOB_JYY", nullptr, false, {}},
    {35, 1, 100, MST_Range, "MOB_TW1", nullptr, false, {}},
    {70, 1, 100, MST_Range, "MOB_TW2", nullptr, false, {}},
    {1, 0, 1, MST_Toggle, "MOB_VIB", offOn, false, {}},
    {0, 0, 1, MST_Toggle, "FEM_FRM", offOn, false, {}},
    {40, 1, 100, MST_Range, "MOB_MSX", nullptr, false, {}},
    {40, 1, 100, MST_Range, "MOB_MSY", nullptr, false, {}},
    {0, 0, 1, MST_Toggle, "FEA_HRF", offOn, false, {}},
    {0, 0, 1, MST_Toggle, "FEA_CSC", XBOXControlSchemes, false, {}},
    {1, 0, 1, MST_Toggle, "MOB_ATC", offOn, false, {}},
    {0, 0, 1, MST_Toggle, "FEA_RPK", offOn, false, {}},
};
} // extern "C"

namespace {
// RQCaps indices (RQCapability, DWARF TERAMATI).
enum : int32 { RQC_ATC = 4, RQC_PVR = 5, RQC_SlowGPU = 14 };
// OS_SystemChip values used below (anonymous enum in DWARF:
// OSDC_A3=0 .. OSDC_UnknownAndroid=19, TERAMATI).
enum : int32 {
    OSDC_A5 = 2,
    OSDC_A5X = 3,
    OSDC_A6 = 4,
    OSDC_A6X = 5,
    OSDC_Tegra2 = 12,
    OSDC_Tegra3 = 13,
    OSDC_Tegra4 = 14,
    OSDC_TegraX1 = 16,
    OSDC_AmazonFire = 17,
    OSDC_UnknownAndroid = 19,
};
// OS_SystemForm: OSDF_Tablet=0, OSDF_Phone=1 (DWARF).
enum : int32 { OSDF_Phone = 1 };
} // namespace

// 0x36A984. Copies setupValues into settings (value=defValue,
// visible=true; name/values fall back to defaultName /
// defaultValues when null), then overrides Visuals /
// Resolution / DrawDistance / Shadows / CarReflections per
// OS_SystemChip, then snapshots value into defaultValue for
// all 37. Quirks (TERAMATI): loaded is not touched, the
// pad21 bytes are never written, an out-of-range chip
// (unsigned > 19, so also negative) keeps the setup values,
// and the Tegra2/UnknownAndroid cases leave CarReflections
// at its setup value. The resolution rescale at the Tegra
// cases computes clamp(budget / (screenWidth - 640), 0, 100)
// with arm64 sdiv semantics: width == 640 divides by zero
// and yields 0, width < 640 yields a negative quotient that
// the bic sign-mask clamps to 0 (not abs).
void MobileSettings::Initialize() {
    for (int32 i = 0; i < MS_MAX; i++) {
        Setting& s = settings[i];
        const SettingSetup& setup = setupValues[i];
        s.visible = true;
        s.value = setup.defValue;
        s.min = setup.min;
        s.max = setup.max;
        s.type = setup.type;
        s.name = setup.name ? setup.name : defaultName;
        s.values = setup.values ? setup.values : defaultValues;
    }

    int32 rescaleBudget = 0; // 0 = no rescale (INFERENSI shape)
    switch (msextern::OS_SystemChip()) {
    case 0: // OSDC_A3
    case 1: // OSDC_A4
        settings[MS_Visuals].value = 0;
        settings[MS_Resolution].value = 0;
        settings[MS_Shadows].value = 0;
        settings[MS_DrawDistance].value = 20;
        settings[MS_CarReflections].value = 0;
        break;
    case OSDC_A5:
        settings[MS_Resolution].value = 75;
        settings[MS_DrawDistance].value =
            msextern::OS_SystemForm() == OSDF_Phone ? 65 : 80;
        settings[MS_Visuals].value = 1;
        settings[MS_Shadows].value = 1;
        settings[MS_CarReflections].value = 1;
        break;
    case OSDC_A5X:
        settings[MS_Visuals].value = 2;
        settings[MS_Resolution].value = 60;
        settings[MS_DrawDistance].value = 100;
        settings[MS_Shadows].value = 1;
        settings[MS_CarReflections].value = 1;
        break;
    case OSDC_A6: {
        // Device 9 (OSDD_iPod5 in DWARF) gets the low profile;
        // Shadows and CarReflections share the Visuals value
        // (quirk, TERAMATI).
        bool low = msextern::OS_SystemDevice() == 9;
        int32 visuals = low ? 1 : 2;
        settings[MS_Visuals].value = visuals;
        settings[MS_Resolution].value = low ? 75 : 100;
        settings[MS_DrawDistance].value = low ? 65 : 100;
        settings[MS_Shadows].value = visuals;
        settings[MS_CarReflections].value = visuals;
        break;
    }
    case OSDC_A6X:
        settings[MS_Visuals].value = 3;
        settings[MS_Resolution].value = 80;
        settings[MS_DrawDistance].value = 100;
        settings[MS_Shadows].value = 2;
        settings[MS_CarReflections].value = 2;
        break;
    case OSDC_Tegra2:
        settings[MS_Visuals].value = 2;
        settings[MS_Resolution].value = 70;
        settings[MS_DrawDistance].value = 55;
        settings[MS_Shadows].value = 1;
        rescaleBudget = 16000;
        break;
    case OSDC_Tegra3:
        settings[MS_Visuals].value = 2;
        settings[MS_Resolution].value = 80;
        settings[MS_DrawDistance].value = 80;
        settings[MS_Shadows].value = 1;
        settings[MS_CarReflections].value = 2;
        rescaleBudget = 48000;
        break;
    case OSDC_Tegra4:
    case 15: // OSDC_TegraK1
    case OSDC_TegraX1:
        settings[MS_Visuals].value = 2;
        settings[MS_Resolution].value = 100;
        settings[MS_DrawDistance].value = 60;
        settings[MS_Shadows].value = 2;
        settings[MS_CarReflections].value = 3;
        rescaleBudget = 64000;
        break;
    case OSDC_AmazonFire:
        settings[MS_Visuals].value = 1;
        settings[MS_Resolution].value = 50;
        settings[MS_DrawDistance].value = 55;
        settings[MS_Shadows].value = 1;
        settings[MS_CarReflections].value = 1;
        break;
    case OSDC_UnknownAndroid:
        settings[MS_Visuals].value = 2;
        settings[MS_Resolution].value = 70;
        settings[MS_DrawDistance].value = 55;
        settings[MS_Shadows].value = 1;
        rescaleBudget = 32000;
        break;
    case 6:  // OSDC_A7
    case 7:  // OSDC_A8
    case 8:  // OSDC_A8X
    case 9:  // OSDC_A9
    case 10: // OSDC_A9X
    case 11: // OSDC_A10
    case 18: // OSDC_UnknownApple
        settings[MS_Visuals].value = 3;
        settings[MS_DrawDistance].value = 100;
        settings[MS_Shadows].value = 2;
        settings[MS_Resolution].value =
            msextern::OS_SystemForm() == OSDF_Phone ? 100 : 80;
        settings[MS_CarReflections].value = 3;
        break;
    default:
        break;
    }
    if (rescaleBudget != 0) {
        int32 denom = msextern::OS_ScreenGetWidth() - 640;
        int32 res = denom == 0 ? 0 : rescaleBudget / denom;
        if (res < 0)
            res = 0;
        if (res >= 100)
            res = 100;
        settings[MS_Resolution].value = res;
    }

    for (int32 i = 0; i < MS_MAX; i++)
        settings[i].defaultValue = settings[i].value;
}

// 0x36AC24. Tail call (TERAMATI).
int32 MobileSettings::GetMaxResWidth() {
    return msextern::OS_ScreenGetWidth();
}

// 0x36AC28. Writes int32 count (37), then each value as
// int32. Write results are ignored (TERAMATI).
void MobileSettings::SaveToFile(unsigned long long file) {
    int32 count = MS_MAX;
    msextern::CFileMgr_Write(file, (char*)&count, 4);
    for (int32 i = 0; i < MS_MAX; i++)
        msextern::CFileMgr_Write(file, (char*)&settings[i].value, 4);
}

// 0x36AC88. Adjusts defaultValue (not value) for a slow GPU
// or ATC/PVR caps, then, only if nothing was loaded yet,
// copies every defaultValue back into value. Quirks
// (TERAMATI): AmazonFire (chip 17) skips the ATC/PVR branch
// entirely, the slow-GPU branch never consults the chip, and
// when loaded is already true the defaults diverge from the
// live values.
void MobileSettings::SetRendererDefaults() {
    if (msextern::RQCaps[RQC_SlowGPU]) {
        settings[MS_Visuals].defaultValue = 1;
        settings[MS_Shadows].defaultValue = 0;
        settings[MS_CarReflections].defaultValue = 1;
        if (msextern::RQCaps[RQC_PVR])
            settings[MS_FrameLimiter].defaultValue = 1;
    } else if (msextern::OS_SystemChip() != OSDC_AmazonFire &&
               (msextern::RQCaps[RQC_ATC] ||
                msextern::RQCaps[RQC_PVR])) {
        settings[MS_Shadows].defaultValue = 0;
        settings[MS_Visuals].defaultValue = 1;
    }

    if (!loaded) {
        for (int32 i = 0; i < MS_MAX; i++)
            settings[i].value = settings[i].defaultValue;
    }
}

// 0x36AD40. Sets loaded=true before reading anything (quirk:
// it stays true on an empty/short file), reads an int32
// count, then that many int32 values. An entry whose
// setupValues forceDefault byte is set keeps its
// defaultValue instead (the file value is still read and
// discarded). Quirks (TERAMATI): count is not clamped to 37
// (a larger count overruns settings and reads setupValues
// out of bounds), values are not clamped to min/max, read
// results are ignored and the temp is zeroed each iteration
// so a short read yields 0, and count < 1 loads nothing.
void MobileSettings::LoadFromFile(unsigned long long file) {
    loaded = true;
    int32 count = 0;
    void* handle =
        reinterpret_cast<void*>(static_cast<uintptr_t>(file));
    msextern::OS_FileRead(handle, &count, 4);
    for (int64 i = 0; i < count; i++) {
        int32 value = 0;
        msextern::OS_FileRead(handle, &value, 4);
        settings[i].value =
            setupValues[i].forceDefault ? settings[i].defaultValue
                                        : value;
    }
}

// 0x36ADF4. Free aim only when Targeting == TM_FREE_AIM and
// no coop game is running; any other value (including > 1)
// is false without consulting coop (TERAMATI).
bool MobileSettings::IsFreeAimMode() {
    if (settings[MS_Targeting].value != TM_FREE_AIM)
        return false;
    return !msextern::IsCoopGameGoingOn();
}

// 0x36AE30. Lock-on when Targeting == TM_LOCK_ON, otherwise
// (any nonzero value, quirk) it defers to coop state.
bool MobileSettings::IsLockOnMode() {
    if (settings[MS_Targeting].value == TM_LOCK_ON)
        return true;
    return msextern::IsCoopGameGoingOn();
}
