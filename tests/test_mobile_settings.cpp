// Host tests for MobileSettings (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak (declared up front, defined out-of-line);
// not-yet-reversed externals get strong inert stubs. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/MobileSettings.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static int32 g_chip, g_form, g_device, g_width;
static bool g_coop;
static int g_coopCalls;
static int32 g_written[64];
static int g_writeCount;
static unsigned long long g_writeFile;
static const int32* g_readData;
static int g_readAvail, g_readPos;
static void* g_readHandle;

// ---- weak stubs: already reversed ---------------------------------
// CFileMgr::Write (Core/FileMgr.cpp).
WEAK int32 stub_Write(unsigned long long file, char* buf, int32 size)
    asm("_ZN8CFileMgr5WriteEyPci");
WEAK int32 stub_Write(unsigned long long file, char* buf, int32 size) {
    g_writeFile = file;
    if (size == 4 && g_writeCount < 64)
        std::memcpy(&g_written[g_writeCount], buf, 4);
    g_writeCount++;
    return size;
}
// CGameLogic::IsCoopGameGoingOn (Core/GameLogic.cpp).
WEAK bool stub_Coop() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
WEAK bool stub_Coop() {
    g_coopCalls++;
    return g_coop;
}

// ---- strong inert stubs: not yet reversed -------------------------
// OSWrapper platform layer (library, unmapped/wrapper-known).
int32 stub_Chip() asm("_Z13OS_SystemChipv");
int32 stub_Chip() { return g_chip; }
int32 stub_Form() asm("_Z13OS_SystemFormv");
int32 stub_Form() { return g_form; }
int32 stub_Device() asm("_Z15OS_SystemDevicev");
int32 stub_Device() { return g_device; }
int32 stub_Width() asm("_Z17OS_ScreenGetWidthv");
int32 stub_Width() { return g_width; }
int32 stub_FileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i");
int32 stub_FileRead(void* file, void* data, int32 size) {
    g_readHandle = file;
    if (size == 4 && g_readPos < g_readAvail) {
        std::memcpy(data, &g_readData[g_readPos++], 4);
        return 4;
    }
    return 0; // short read: buffer left untouched
}
extern bool RQCaps[16] asm("RQCaps"); // 0x896130, bool[16] DWARF
bool RQCaps[16];

// Raw access to the TU's setup table (0x28 stride,
// forceDefault at +0x20, name at +0x10) to exercise branches
// the locked data never takes.
extern "C" char setupValues[];

static MobileSettings::Setting& S(int32 i) {
    return MobileSettings::settings[i];
}
static void CheckProfile(int32 visuals, int32 res, int32 draw,
                         int32 shadows, int32 carRefl) {
    CHECK(S(MS_Visuals).value == visuals);
    CHECK(S(MS_Resolution).value == res);
    CHECK(S(MS_DrawDistance).value == draw);
    CHECK(S(MS_Shadows).value == shadows);
    CHECK(S(MS_CarReflections).value == carRefl);
    // Initialize snapshots value into defaultValue.
    for (int32 i = 0; i < MS_MAX; i++)
        CHECK(S(i).defaultValue == S(i).value);
}

int main() {
    // ---- Initialize: unknown chip keeps setup values ----------
    g_chip = 99;
    MobileSettings::loaded = true;
    S(0).pad21[0] = 0xAB;
    MobileSettings::Initialize();
    CHECK(MobileSettings::loaded); // untouched (quirk)
    CHECK(S(0).pad21[0] == 0xAB);  // pad never written (quirk)
    CheckProfile(1, 65, 70, 1, 1);
    CHECK(std::strcmp(S(MS_Visuals).name, "MOB_VS") == 0);
    CHECK(std::strcmp(S(MS_Visuals).values[0], "MOB_VS0") == 0);
    CHECK(std::strcmp(S(MS_Visuals).values[4], "") == 0);
    // Range entries have null setup values -> defaultValues.
    CHECK(std::strcmp(S(MS_Resolution).values[0], "FM_MC10") == 0);
    CHECK(S(MS_Resolution).type == MST_Range);
    CHECK(S(MS_DefaultStation).min == 1);
    CHECK(S(MS_DefaultStation).max == 12);
    CHECK(std::strcmp(S(MS_DefaultStation).values[11], "FEA_NON") ==
          0);
    for (int32 i = 0; i < MS_MAX; i++)
        CHECK(S(i).visible);
    g_chip = -1; // unsigned > 19: also the default branch
    MobileSettings::Initialize();
    CheckProfile(1, 65, 70, 1, 1);

    // Name fallback: null setup name -> defaultName.
    void* savedName;
    std::memcpy(&savedName, setupValues + 0x10, sizeof(savedName));
    void* nullName = nullptr;
    std::memcpy(setupValues + 0x10, &nullName, sizeof(nullName));
    MobileSettings::Initialize();
    CHECK(std::strcmp(S(0).name, "FM_MC10") == 0);
    std::memcpy(setupValues + 0x10, &savedName, sizeof(savedName));

    // ---- Initialize: per-chip profiles -------------------------
    g_chip = 0; // A3
    MobileSettings::Initialize();
    CheckProfile(0, 0, 20, 0, 0);
    g_chip = 2; // A5, phone vs tablet
    g_form = 1;
    MobileSettings::Initialize();
    CheckProfile(1, 75, 65, 1, 1);
    g_form = 0;
    MobileSettings::Initialize();
    CheckProfile(1, 75, 80, 1, 1);
    g_chip = 3; // A5X
    MobileSettings::Initialize();
    CheckProfile(2, 60, 100, 1, 1);
    g_chip = 4; // A6: device 9 low, shadows/carRefl = visuals
    g_device = 9;
    MobileSettings::Initialize();
    CheckProfile(1, 75, 65, 1, 1);
    g_device = 3;
    MobileSettings::Initialize();
    CheckProfile(2, 100, 100, 2, 2);
    g_chip = 5; // A6X
    MobileSettings::Initialize();
    CheckProfile(3, 80, 100, 2, 2);
    g_chip = 18; // UnknownApple: high profile, form picks res
    g_form = 1;
    MobileSettings::Initialize();
    CheckProfile(3, 100, 100, 2, 3);
    g_form = 0;
    MobileSettings::Initialize();
    CheckProfile(3, 80, 100, 2, 3);
    g_chip = 17; // AmazonFire
    MobileSettings::Initialize();
    CheckProfile(1, 50, 55, 1, 1);

    // Tegra rescale: clamp(budget / (width - 640), 0, 100),
    // CarReflections untouched on Tegra2/UnknownAndroid.
    g_chip = 12; // Tegra2, budget 16000
    g_width = 1280;
    MobileSettings::Initialize();
    CheckProfile(2, 25, 55, 1, 1);
    g_width = 640; // divide by zero -> 0 (arm64 sdiv quirk)
    MobileSettings::Initialize();
    CHECK(S(MS_Resolution).value == 0);
    g_width = 320; // negative quotient -> clamped 0, not abs
    MobileSettings::Initialize();
    CHECK(S(MS_Resolution).value == 0);
    g_width = 641; // huge quotient -> clamped 100
    MobileSettings::Initialize();
    CHECK(S(MS_Resolution).value == 100);
    g_chip = 13; // Tegra3, budget 48000
    g_width = 1280;
    MobileSettings::Initialize();
    CheckProfile(2, 75, 80, 1, 2);
    g_chip = 16; // TegraX1, budget 64000
    MobileSettings::Initialize();
    CheckProfile(2, 100, 60, 2, 3);
    g_chip = 19; // UnknownAndroid, budget 32000
    MobileSettings::Initialize();
    CheckProfile(2, 50, 55, 1, 1);

    // ---- GetMaxResWidth ----------------------------------------
    g_width = 1920;
    CHECK(MobileSettings::GetMaxResWidth() == 1920);

    // ---- SaveToFile --------------------------------------------
    for (int32 i = 0; i < MS_MAX; i++)
        S(i).value = i * 3 - 20;
    g_writeCount = 0;
    MobileSettings::SaveToFile(0x1234);
    CHECK(g_writeFile == 0x1234);
    CHECK(g_writeCount == 1 + MS_MAX);
    CHECK(g_written[0] == MS_MAX);
    for (int32 i = 0; i < MS_MAX; i++)
        CHECK(g_written[1 + i] == i * 3 - 20);

    // ---- LoadFromFile ------------------------------------------
    {
        const int32 data[] = {3, 11, 22, 33};
        g_readData = data;
        g_readAvail = 4;
        g_readPos = 0;
        MobileSettings::loaded = false;
        MobileSettings::LoadFromFile(0x99);
        CHECK(MobileSettings::loaded);
        CHECK(g_readHandle == reinterpret_cast<void*>(0x99));
        CHECK(S(0).value == 11 && S(1).value == 22 &&
              S(2).value == 33);
        CHECK(S(3).value == 3 * 3 - 20); // beyond count: kept
    }
    {
        // forceDefault entry keeps defaultValue, file value
        // still consumed.
        setupValues[1 * 0x28 + 0x20] = 1;
        S(1).defaultValue = 77;
        const int32 data[] = {2, 5, 6};
        g_readData = data;
        g_readAvail = 3;
        g_readPos = 0;
        MobileSettings::LoadFromFile(1);
        CHECK(S(0).value == 5);
        CHECK(S(1).value == 77);
        CHECK(g_readPos == 3);
        setupValues[1 * 0x28 + 0x20] = 0;
    }
    {
        // Short read: temp zeroed each iteration -> 0.
        const int32 data[] = {2, 9};
        g_readData = data;
        g_readAvail = 2;
        g_readPos = 0;
        MobileSettings::LoadFromFile(1);
        CHECK(S(0).value == 9);
        CHECK(S(1).value == 0);
    }
    {
        // count < 1 loads nothing but loaded stays true.
        const int32 data[] = {-5};
        g_readData = data;
        g_readAvail = 1;
        g_readPos = 0;
        S(0).value = 42;
        MobileSettings::loaded = false;
        MobileSettings::LoadFromFile(1);
        CHECK(MobileSettings::loaded);
        CHECK(S(0).value == 42);
    }

    // ---- SetRendererDefaults -----------------------------------
    g_chip = 99;
    MobileSettings::Initialize();
    std::memset(RQCaps, 0, sizeof(RQCaps));
    RQCaps[14] = true; // SlowGPU
    RQCaps[5] = true;  // PVR
    MobileSettings::loaded = false;
    MobileSettings::SetRendererDefaults();
    CHECK(S(MS_Visuals).defaultValue == 1);
    CHECK(S(MS_Shadows).defaultValue == 0);
    CHECK(S(MS_CarReflections).defaultValue == 1);
    CHECK(S(MS_FrameLimiter).defaultValue == 1);
    CHECK(S(MS_Shadows).value == 0); // copied back: not loaded
    // Loaded: defaults change, live values do not (quirk).
    S(MS_Shadows).value = 2;
    MobileSettings::loaded = true;
    MobileSettings::SetRendererDefaults();
    CHECK(S(MS_Shadows).value == 2);
    CHECK(S(MS_Shadows).defaultValue == 0);
    // ATC/PVR branch (not slow, not AmazonFire).
    std::memset(RQCaps, 0, sizeof(RQCaps));
    RQCaps[4] = true; // ATC
    S(MS_Visuals).defaultValue = 3;
    S(MS_Shadows).defaultValue = 2;
    S(MS_CarReflections).defaultValue = 3;
    MobileSettings::SetRendererDefaults();
    CHECK(S(MS_Visuals).defaultValue == 1);
    CHECK(S(MS_Shadows).defaultValue == 0);
    CHECK(S(MS_CarReflections).defaultValue == 3); // untouched
    // AmazonFire skips the ATC/PVR branch entirely.
    g_chip = 17;
    S(MS_Visuals).defaultValue = 3;
    S(MS_Shadows).defaultValue = 2;
    MobileSettings::SetRendererDefaults();
    CHECK(S(MS_Visuals).defaultValue == 3);
    CHECK(S(MS_Shadows).defaultValue == 2);
    // No caps: nothing changes.
    std::memset(RQCaps, 0, sizeof(RQCaps));
    g_chip = 99;
    MobileSettings::SetRendererDefaults();
    CHECK(S(MS_Visuals).defaultValue == 3);

    // ---- IsFreeAimMode / IsLockOnMode --------------------------
    g_coop = false;
    S(MS_Targeting).value = 0;
    g_coopCalls = 0;
    CHECK(!MobileSettings::IsFreeAimMode());
    CHECK(MobileSettings::IsLockOnMode());
    CHECK(g_coopCalls == 0); // neither consults coop
    S(MS_Targeting).value = 1;
    CHECK(MobileSettings::IsFreeAimMode());
    CHECK(!MobileSettings::IsLockOnMode());
    g_coop = true;
    CHECK(!MobileSettings::IsFreeAimMode());
    CHECK(MobileSettings::IsLockOnMode());
    // Out-of-range targeting: free=false without coop call,
    // lock-on defers to coop (quirk).
    S(MS_Targeting).value = 2;
    g_coopCalls = 0;
    CHECK(!MobileSettings::IsFreeAimMode());
    CHECK(g_coopCalls == 0);
    CHECK(MobileSettings::IsLockOnMode());
    g_coop = false;
    CHECK(!MobileSettings::IsLockOnMode());
    S(MS_Targeting).value = -1;
    CHECK(!MobileSettings::IsFreeAimMode());
    CHECK(!MobileSettings::IsLockOnMode());

    if (failures == 0)
        std::printf("test_mobile_settings: all checks passed\n");
    return failures ? 1 : 0;
}
