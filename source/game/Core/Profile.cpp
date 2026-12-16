#include "Profile.h"

#include <cmath>

#include "Debug.h"

// Reimplemented from arm64 disassembly of the locked target build:
//   Initialise     0x4F2594 (204 bytes)
//   SuspendProfile 0x4F2660 (64 bytes)
//   ShowResults    0x4F26A0 (304 bytes)
//
// External (TERAMATI): CDebug::DebugLog(const char*, ...) via PLT
// 0x227320 (GOT 0x844A40, R_AARCH64_JUMP_SLOT
// _ZN6CDebug8DebugLogEPKcz, defined at 0x3C0654; canonical header
// Debug.h, where it is an inline no-op in this build). No other
// calls; all state is the seven static arrays (GOT relocations
// R_AARCH64_GLOB_DAT to 0xBC3C28..0xBC3CEC, nm sizes 0x1C each,
// ms_pProfileString 0x38).
//
// Quirks kept:
// - Initialise sets ms_aBarColours[1..6] only; [0] is never
//   written (TERAMATI: the .rodata q-load at 0x750650 lands at
//   +0x04 and the 0xFFFFFFFFFFFF0000 store at +0x14), so it keeps
//   whatever it held (0 in BSS on first run). It likewise leaves
//   ms_afStartTime/ms_afEndTime/ms_afCumulativeTime untouched;
//   only the two max arrays are zeroed.
// - SuspendProfile computes 0.0f - start, not -start: a +0 start
//   yields +0 end time, where unary minus would yield -0. The
//   index is scaled unchecked (mov w8,w0; lsl x8,x8,#2), so an
//   out-of-range/negative eProfile indexes far outside the
//   arrays exactly as the original does.
// - ShowResults prints nothing; it only folds end/cumulative
//   into the max arrays. Slot 0 uses fmaxnm (std::fmax: a NaN on
//   either side yields the other operand), while slots 1..6 use
//   a strict-greater select (fcmp/csel, bitwise copy): there a
//   NaN max stays NaN, a NaN value never wins, and equal values
//   (incl. -0 vs +0) keep the old max bits. A uniform source
//   loop compiled with finite-math assumptions is INFERENSI;
//   the differing codegen is TERAMATI and preserved as-is.

float CProfile::ms_afStartTime[7];
float CProfile::ms_afEndTime[7];
float CProfile::ms_afCumulativeTime[7];
uint32 CProfile::ms_aBarColours[7];
char* CProfile::ms_pProfileString[7];
float CProfile::ms_afMaxEndTime[7];
float CProfile::ms_afMaxCumulativeTime[7];

// 0x4F2594. Strings TERAMATI at 0x750660..0x7506C3; colours
// TERAMATI from the 0x750650 q-load + immediate store (see quirk
// note on [0] above).
void CProfile::Initialise() {
    CDebug::DebugLog("Initialising CProfile...\n");

    ms_pProfileString[PROFILE_TOTAL_FRAME_TIME] =
        const_cast<char*>("Frame rate");
    ms_pProfileString[PROFILE_PHYSICS_TIME] =
        const_cast<char*>("Physics");
    ms_pProfileString[PROFILE_COLLISION_TIME] =
        const_cast<char*>("Collision");
    ms_pProfileString[PROFILE_PED_AI_TIME] =
        const_cast<char*>("Ped AI");
    ms_pProfileString[PROFILE_TOTAL_PROCESS_TIME] =
        const_cast<char*>("Processing time");
    ms_pProfileString[PROFILE_TOTAL_RENDER_TIME] =
        const_cast<char*>("Rendering time");
    ms_pProfileString[PROFILE_TOTAL] = const_cast<char*>("Total");

    ms_aBarColours[1] = 0xFFFF7F00u;
    ms_aBarColours[2] = 0xFFFFFF00u;
    ms_aBarColours[3] = 0xFF0000FFu;
    ms_aBarColours[4] = 0xFF00FF00u;
    ms_aBarColours[5] = 0xFFFF0000u;
    ms_aBarColours[6] = 0xFFFFFFFFu;

    for (int32 i = 0; i < 7; ++i) {
        ms_afMaxEndTime[i] = 0.0f;
        ms_afMaxCumulativeTime[i] = 0.0f;
    }

    CDebug::DebugLog("CProfile ready\n");
}

// 0x4F2660.
void CProfile::SuspendProfile(eProfile profile) {
    const float end = 0.0f - ms_afStartTime[profile];
    ms_afEndTime[profile] = end;
    ms_afCumulativeTime[profile] = end + ms_afCumulativeTime[profile];
}

// 0x4F26A0. Fully unrolled in the original; slot 0 differs from
// slots 1..6 (see quirk note above).
void CProfile::ShowResults() {
    ms_afMaxEndTime[0] = std::fmax(ms_afEndTime[0], ms_afMaxEndTime[0]);
    ms_afMaxCumulativeTime[0] =
        std::fmax(ms_afCumulativeTime[0], ms_afMaxCumulativeTime[0]);
    for (int32 i = 1; i < 7; ++i) {
        if (ms_afEndTime[i] > ms_afMaxEndTime[i])
            ms_afMaxEndTime[i] = ms_afEndTime[i];
        if (ms_afCumulativeTime[i] > ms_afMaxCumulativeTime[i])
            ms_afMaxCumulativeTime[i] = ms_afCumulativeTime[i];
    }
}
