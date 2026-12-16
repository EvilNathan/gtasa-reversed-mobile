#pragma once

#include "../../core/Types.h"

// CProfile — original Core/Profile.h (DWARF: eProfile decl
// Profile.h:27, byte_size 4; CProfile decl Profile.h:41,
// byte_size 0x01, members Profile.h:44-50, methods :53-59).
// All 3 ledger symbols reimplemented in Profile.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting):
// Initialise 0x4F2594, SuspendProfile 0x4F2660, ShowResults
// 0x4F26A0. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/nm of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI): no instance members at all — sizeof is
// the 1-byte empty-class size, every member and method is
// static (no this formal in DWARF), so there are no instance
// offsets to validate; the static arrays' sizes are pinned
// below instead. StartProfile/EndProfile/ResetProfile/
// ResumeProfile are declared in DWARF (Profile.h:54-57) but
// have no symbol in the locked build (inlined everywhere or
// dead; BELUM TERBUKTI which), so they are declared only.

enum eProfile {
    PROFILE_TOTAL_FRAME_TIME = 0,
    PROFILE_PHYSICS_TIME = 1,
    PROFILE_COLLISION_TIME = 2,
    PROFILE_PED_AI_TIME = 3,
    PROFILE_TOTAL_PROCESS_TIME = 4,
    PROFILE_TOTAL_RENDER_TIME = 5,
    PROFILE_TOTAL = 6,
    PROFILE_LAST_PROFILE = 7,
};

class CProfile {
public:
    static float ms_afStartTime[7];        // 0xBC3C28 (Profile.h:44)
    static float ms_afEndTime[7];          // 0xBC3C44 (Profile.h:45)
    static float ms_afCumulativeTime[7];   // 0xBC3C60 (Profile.h:46)
    static uint32 ms_aBarColours[7];       // 0xBC3C7C (Profile.h:47)
    static char* ms_pProfileString[7];     // 0xBC3C98 (Profile.h:48)
    static float ms_afMaxEndTime[7];       // 0xBC3CD0 (Profile.h:49)
    static float ms_afMaxCumulativeTime[7]; // 0xBC3CEC (Profile.h:50)

    static void Initialise();                    // 0x4F2594
    static void StartProfile(eProfile profile);  // no symbol, see above
    static void EndProfile(eProfile profile);    // no symbol, see above
    static void ResetProfile(eProfile profile);  // no symbol, see above
    static void ResumeProfile(eProfile profile); // no symbol, see above
    static void SuspendProfile(eProfile profile); // 0x4F2660
    static void ShowResults();                   // 0x4F26A0
};

VALIDATE_SIZE(CProfile, 0x01);
static_assert(sizeof(CProfile::ms_afStartTime) == 0x1C, "ms_afStartTime size");
static_assert(sizeof(CProfile::ms_afEndTime) == 0x1C, "ms_afEndTime size");
static_assert(sizeof(CProfile::ms_afCumulativeTime) == 0x1C,
              "ms_afCumulativeTime size");
static_assert(sizeof(CProfile::ms_aBarColours) == 0x1C, "ms_aBarColours size");
static_assert(sizeof(CProfile::ms_pProfileString) == 0x38,
              "ms_pProfileString size");
static_assert(sizeof(CProfile::ms_afMaxEndTime) == 0x1C, "ms_afMaxEndTime size");
static_assert(sizeof(CProfile::ms_afMaxCumulativeTime) == 0x1C,
              "ms_afMaxCumulativeTime size");
static_assert(sizeof(eProfile) == 0x04, "eProfile size");
