// Host tests for CProfile (Core/Profile.cpp). Standalone main;
// build with Profile.cpp only -- its sole external,
// CDebug::DebugLog, is the canonical header's inline no-op, so
// no stub is needed (and the log strings themselves are not
// observable here; they are TERAMATI in the disassembly).
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Profile.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static uint32 Bits(float v) {
    uint32 b;
    std::memcpy(&b, &v, sizeof(b));
    return b;
}

static void ResetAll(float fill) {
    for (int i = 0; i < 7; ++i) {
        CProfile::ms_afStartTime[i] = fill;
        CProfile::ms_afEndTime[i] = fill;
        CProfile::ms_afCumulativeTime[i] = fill;
        CProfile::ms_afMaxEndTime[i] = fill;
        CProfile::ms_afMaxCumulativeTime[i] = fill;
        CProfile::ms_aBarColours[i] = 0xDEADBEEFu;
        CProfile::ms_pProfileString[i] = nullptr;
    }
}

int main() {
    // Initialise: strings in enum order, colours[1..6] set with
    // [0] untouched (quirk), max arrays zeroed (+0 bits), and
    // start/end/cumulative left alone.
    {
        ResetAll(9.0f);
        CProfile::Initialise();
        const char* expect[7] = {"Frame rate", "Physics", "Collision",
                                 "Ped AI", "Processing time",
                                 "Rendering time", "Total"};
        for (int i = 0; i < 7; ++i)
            CHECK(CProfile::ms_pProfileString[i] != nullptr &&
                  std::strcmp(CProfile::ms_pProfileString[i],
                              expect[i]) == 0);
        CHECK(CProfile::ms_aBarColours[0] == 0xDEADBEEFu);
        CHECK(CProfile::ms_aBarColours[1] == 0xFFFF7F00u);
        CHECK(CProfile::ms_aBarColours[2] == 0xFFFFFF00u);
        CHECK(CProfile::ms_aBarColours[3] == 0xFF0000FFu);
        CHECK(CProfile::ms_aBarColours[4] == 0xFF00FF00u);
        CHECK(CProfile::ms_aBarColours[5] == 0xFFFF0000u);
        CHECK(CProfile::ms_aBarColours[6] == 0xFFFFFFFFu);
        for (int i = 0; i < 7; ++i) {
            CHECK(Bits(CProfile::ms_afMaxEndTime[i]) == 0u);
            CHECK(Bits(CProfile::ms_afMaxCumulativeTime[i]) == 0u);
            CHECK(CProfile::ms_afStartTime[i] == 9.0f);
            CHECK(CProfile::ms_afEndTime[i] == 9.0f);
            CHECK(CProfile::ms_afCumulativeTime[i] == 9.0f);
        }
    }

    // SuspendProfile: end = 0 - start, cumulative += end; other
    // slots untouched. +0/-0 start both give +0 end (0.0f - x,
    // not -x).
    {
        ResetAll(1.0f);
        CProfile::ms_afStartTime[PROFILE_PHYSICS_TIME] = -2.5f;
        CProfile::ms_afCumulativeTime[PROFILE_PHYSICS_TIME] = 10.0f;
        CProfile::SuspendProfile(PROFILE_PHYSICS_TIME);
        CHECK(CProfile::ms_afEndTime[PROFILE_PHYSICS_TIME] == 2.5f);
        CHECK(CProfile::ms_afCumulativeTime[PROFILE_PHYSICS_TIME] ==
              12.5f);
        CHECK(CProfile::ms_afEndTime[PROFILE_COLLISION_TIME] == 1.0f);
        CHECK(CProfile::ms_afCumulativeTime[PROFILE_COLLISION_TIME] ==
              1.0f);

        CProfile::ms_afStartTime[PROFILE_TOTAL] = 0.0f;
        CProfile::ms_afCumulativeTime[PROFILE_TOTAL] = 0.0f;
        CProfile::SuspendProfile(PROFILE_TOTAL);
        CHECK(Bits(CProfile::ms_afEndTime[PROFILE_TOTAL]) == 0u);

        CProfile::ms_afStartTime[PROFILE_TOTAL] = -0.0f;
        CProfile::SuspendProfile(PROFILE_TOTAL);
        CHECK(Bits(CProfile::ms_afEndTime[PROFILE_TOTAL]) == 0u);
    }

    // ShowResults: plain max folding for every slot.
    {
        ResetAll(0.0f);
        for (int i = 0; i < 7; ++i) {
            CProfile::ms_afEndTime[i] = static_cast<float>(i) - 3.0f;
            CProfile::ms_afMaxEndTime[i] = 0.5f;
            CProfile::ms_afCumulativeTime[i] =
                10.0f - static_cast<float>(i);
            CProfile::ms_afMaxCumulativeTime[i] = 6.0f;
        }
        CProfile::ShowResults();
        for (int i = 0; i < 7; ++i) {
            const float e = static_cast<float>(i) - 3.0f;
            const float c = 10.0f - static_cast<float>(i);
            CHECK(CProfile::ms_afMaxEndTime[i] == (e > 0.5f ? e : 0.5f));
            CHECK(CProfile::ms_afMaxCumulativeTime[i] ==
                  (c > 6.0f ? c : 6.0f));
        }
    }

    // ShowResults quirk: slot 0 is fmaxnm, slots 1..6 are a
    // strict-greater select. NaN max: slot 0 recovers the value,
    // slot 1 keeps NaN. NaN value never wins anywhere. Equal
    // -0 max vs +0 value: slot 1 keeps -0 bits.
    {
        ResetAll(0.0f);
        CProfile::ms_afEndTime[0] = 5.0f;
        CProfile::ms_afMaxEndTime[0] = NAN;
        CProfile::ms_afEndTime[1] = 5.0f;
        CProfile::ms_afMaxEndTime[1] = NAN;
        CProfile::ms_afCumulativeTime[0] = NAN;
        CProfile::ms_afMaxCumulativeTime[0] = 7.0f;
        CProfile::ms_afCumulativeTime[1] = NAN;
        CProfile::ms_afMaxCumulativeTime[1] = 7.0f;
        CProfile::ms_afEndTime[2] = 0.0f;
        CProfile::ms_afMaxEndTime[2] = -0.0f;
        CProfile::ShowResults();
        CHECK(CProfile::ms_afMaxEndTime[0] == 5.0f);
        CHECK(std::isnan(CProfile::ms_afMaxEndTime[1]));
        CHECK(CProfile::ms_afMaxCumulativeTime[0] == 7.0f);
        CHECK(CProfile::ms_afMaxCumulativeTime[1] == 7.0f);
        CHECK(Bits(CProfile::ms_afMaxEndTime[2]) == 0x80000000u);
    }

    if (failures == 0)
        std::printf("test_profile: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
