// Host tests for CRestart (reversed, NOT verified on device).
// Externals stubbed here; all three are already reversed in other
// repo files (Stats.cpp, Zones.cpp, GenericGameStorage.cpp), so
// their stubs are weak, attribute in front of the out-of-line
// definition.
#include "../source/game/Control/Restart.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Zones.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording stubs ----
static float g_stat181;
static int g_statCalls;
static int g_levelCalls;
// Level by z sign: z > 0 -> SF(2), z < 0 -> GENERIC(0), else LA(1).
WEAK float CStats::GetStatValue(uint16 stat) {
    g_statCalls++;
    CHECK(stat == 181);
    return g_stat181;
}
WEAK eLevelName CTheZones::GetLevelFromPosition(const CVector* pos) {
    g_levelCalls++;
    if (pos->z > 0.0f)
        return LEVEL_SANFRANCISCO;
    if (pos->z < 0.0f)
        return LEVEL_GENERIC;
    return LEVEL_LOSANGELES;
}

static std::vector<uint8> g_buffer;
static std::size_t g_readPos;
WEAK bool CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_buffer.insert(g_buffer.end(), bytes, bytes + size);
    return true;
}
WEAK bool CGenericGameStorage::_LoadDataFromWorkBuffer(void* data,
                                                       int32 size) {
    std::memcpy(data, g_buffer.data() + g_readPos, size);
    g_readPos += size;
    return true;
}

static void Reset() {
    CRestart::Initialise();
    // Initialise leaves these; zero them for a clean slate.
    std::memset(CRestart::HospitalRestartWhenToUse, 0,
                sizeof(CRestart::HospitalRestartWhenToUse));
    std::memset(CRestart::PoliceRestartWhenToUse, 0,
                sizeof(CRestart::PoliceRestartWhenToUse));
    CRestart::ExtraHospitalRestartCoors = CVector(0, 0, 0);
    CRestart::ExtraHospitalRestartHeading = 0.0f;
    CRestart::ExtraPoliceStationRestartCoors = CVector(0, 0, 0);
    CRestart::ExtraPoliceStationRestartHeading = 0.0f;
    CRestart::OverrideRespawnBasePointForMission = CVector(0, 0, 0);
    g_stat181 = 0.0f;
    g_statCalls = 0;
    g_levelCalls = 0;
    g_buffer.clear();
    g_readPos = 0;
}

int main() {
    CVector out;
    float heading;

    // Initialise: clears points/headings/counts/flags/radii, sets
    // fade flags, but NOT WhenToUse / Extra coors+headings / mission
    // coors.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(1, 2, 3), 4.0f, 5);
    CRestart::AddPoliceRestartPoint(CVector(6, 7, 8), 9.0f, 10);
    CRestart::OverrideNextRestart(CVector(1, 1, 1), 2.0f);
    CRestart::bFadeInAfterNextDeath = 0;
    CRestart::bFadeInAfterNextArrest = 0;
    CRestart::ExtraHospitalRestartCoors = CVector(3, 3, 3);
    CRestart::ExtraHospitalRestartRadius = 7.0f;
    CRestart::ExtraHospitalRestartHeading = 8.0f;
    CRestart::ExtraPoliceStationRestartRadius = 7.0f;
    CRestart::SetRespawnPointForDurationOfMission(CVector(4, 4, 4));
    CRestart::Initialise();
    CHECK(CRestart::NumberOfHospitalRestarts == 0);
    CHECK(CRestart::NumberOfPoliceRestarts == 0);
    CHECK(CRestart::HospitalRestartPoints[0].x == 0.0f);
    CHECK(CRestart::HospitalRestartHeadings[0] == 0.0f);
    CHECK(CRestart::PoliceRestartPoints[0].z == 0.0f);
    CHECK(CRestart::bOverrideRestart == 0);
    CHECK(CRestart::OverridePosition.x == 0.0f);
    CHECK(CRestart::OverrideHeading == 0.0f);
    CHECK(CRestart::bFadeInAfterNextDeath == 1);
    CHECK(CRestart::bFadeInAfterNextArrest == 1);
    CHECK(CRestart::ExtraHospitalRestartRadius == 0.0f);
    CHECK(CRestart::ExtraPoliceStationRestartRadius == 0.0f);
    CHECK(!CRestart::bOverrideRespawnBasePointForMission);
    CHECK(CRestart::HospitalRestartWhenToUse[0] == 5);   // not cleared
    CHECK(CRestart::PoliceRestartWhenToUse[0] == 10);    // not cleared
    CHECK(CRestart::ExtraHospitalRestartCoors.x == 3.0f); // not cleared
    CHECK(CRestart::ExtraHospitalRestartHeading == 8.0f);
    CHECK(CRestart::OverrideRespawnBasePointForMission.x == 4.0f);

    // Add: appends in order.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(10, 0, 0), 1.5f, 3);
    CRestart::AddHospitalRestartPoint(CVector(20, 0, 0), 2.5f, 0);
    CHECK(CRestart::NumberOfHospitalRestarts == 2);
    CHECK(CRestart::HospitalRestartPoints[1].x == 20.0f);
    CHECK(CRestart::HospitalRestartHeadings[0] == 1.5f);
    CHECK(CRestart::HospitalRestartWhenToUse[0] == 3);

    // Closest wins; stat gate: whenToUse 3 > stat 0 skips point 0
    // even though nearer; equal stat passes.
    out = CVector(-1, -1, -1);
    heading = -1.0f;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 20.0f && heading == 2.5f);
    CHECK(g_statCalls == 2); // re-read per point
    g_stat181 = 3.0f;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 10.0f && heading == 1.5f);

    // Tie: first point wins (strict <).
    Reset();
    CRestart::AddPoliceRestartPoint(CVector(10, 0, 0), 1.0f, 0);
    CRestart::AddPoliceRestartPoint(CVector(-10, 0, 0), 2.0f, 0);
    CRestart::FindClosestPoliceRestartPoint(CVector(0, 0, 0), &out, &heading);
    CHECK(out.x == 10.0f && heading == 1.0f);

    // Different level counts 6x: near SF point (z>0) loses to
    // farther LA point. Generic level (z<0): no penalty, and the
    // per-point level is never queried.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(10, 0, 0.001f), 1.0f, 0);
    CRestart::AddHospitalRestartPoint(CVector(30, 0, 0), 2.0f, 0);
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 30.0f);
    g_levelCalls = 0;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, -1), &out,
                                              &heading);
    CHECK(out.x == 10.0f);      // no 6x penalty from generic level
    CHECK(g_levelCalls == 1);   // only the search position

    // No points: out/heading untouched, level still queried once.
    Reset();
    out = CVector(9, 9, 9);
    heading = 9.0f;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 9.0f && heading == 9.0f);
    CHECK(g_levelCalls == 1 && g_statCalls == 0);

    // Best-distance asymmetry: 10000000 hospital vs 99999.9 police.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(100000, 0, 0), 1.0f, 0);
    CRestart::AddPoliceRestartPoint(CVector(100000, 0, 0), 1.0f, 0);
    out = CVector(9, 9, 9);
    CRestart::FindClosestPoliceRestartPoint(CVector(0, 0, 0), &out, &heading);
    CHECK(out.x == 9.0f); // 100000 >= 99999.9: not chosen
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 100000.0f);

    // Extra radius: 2D only (z ignored), strict <, radius > 0.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(1, 0, 0), 1.0f, 0);
    CRestart::ExtraHospitalRestartCoors = CVector(3, 4, 1000);
    CRestart::ExtraHospitalRestartRadius = 5.0f;
    CRestart::ExtraHospitalRestartHeading = 7.0f;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 1.0f); // distance exactly 5 is not < 5
    CRestart::ExtraHospitalRestartRadius = 5.1f;
    g_levelCalls = 0;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, -500), &out,
                                              &heading);
    CHECK(out.x == 3.0f && out.z == 1000.0f && heading == 7.0f);
    CHECK(g_levelCalls == 0); // extra wins before level query

    // Override wins over everything, is consumed, and leaves a
    // pending mission base point set.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(1, 0, 0), 1.0f, 0);
    CRestart::SetRespawnPointForDurationOfMission(CVector(50, 0, 0));
    CRestart::OverrideNextRestart(CVector(8, 8, 8), 3.0f);
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 8.0f && heading == 3.0f);
    CHECK(CRestart::bOverrideRestart == 0);
    CHECK(CRestart::bOverrideRespawnBasePointForMission); // untouched

    // Mission base replaces search position and is consumed;
    // Cancel/Clear only clear their flag.
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 1.0f);
    CHECK(!CRestart::bOverrideRespawnBasePointForMission);
    CRestart::OverrideNextRestart(CVector(8, 8, 8), 3.0f);
    CRestart::CancelOverrideRestart();
    CHECK(CRestart::bOverrideRestart == 0);
    CHECK(CRestart::OverridePosition.x == 8.0f); // not cleared
    CRestart::SetRespawnPointForDurationOfMission(CVector(5, 5, 5));
    CRestart::ClearRespawnPointForDurationOfMission();
    CHECK(!CRestart::bOverrideRespawnBasePointForMission);
    CHECK(CRestart::OverrideRespawnBasePointForMission.x == 5.0f);

    // Mission base feeds the Extra test (search pos replaced first).
    Reset();
    CRestart::ExtraPoliceStationRestartCoors = CVector(100, 0, 0);
    CRestart::ExtraPoliceStationRestartRadius = 10.0f;
    CRestart::ExtraPoliceStationRestartHeading = 6.0f;
    CRestart::SetRespawnPointForDurationOfMission(CVector(105, 0, 0));
    CRestart::FindClosestPoliceRestartPoint(CVector(0, 0, 0), &out, &heading);
    CHECK(out.x == 100.0f && heading == 6.0f);

    // NaN distance updates best (b.ge fall-through): NaN point
    // listed first is chosen over a real farther point only if the
    // real one is not closer than NaN-best... best becomes NaN, so
    // !(dist >= NaN) is true and the real point then replaces it.
    // A lone NaN point is chosen.
    Reset();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CRestart::AddHospitalRestartPoint(CVector(nan, 0, 0), 4.0f, 0);
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(std::isnan(out.x) && heading == 4.0f);
    // NaN stat passes the gate.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(10, 0, 0), 1.0f, 999);
    g_stat181 = nan;
    CRestart::FindClosestHospitalRestartPoint(CVector(0, 0, 0), &out,
                                              &heading);
    CHECK(out.x == 10.0f);

    // Save/Load round-trip and exact byte size:
    // 2 + 2*20 + 2 + 1*20 + 1 + 12 + 1 + 1 + 12 + 4 + 4 + 12 + 4 + 4.
    Reset();
    CRestart::AddHospitalRestartPoint(CVector(1, 2, 3), 1.5f, 7);
    CRestart::AddHospitalRestartPoint(CVector(4, 5, 6), 2.5f, 8);
    CRestart::AddPoliceRestartPoint(CVector(7, 8, 9), 3.5f, 9);
    CRestart::OverrideNextRestart(CVector(10, 11, 12), 13.0f);
    CRestart::bFadeInAfterNextDeath = 0;
    CRestart::bFadeInAfterNextArrest = 1;
    CRestart::ExtraHospitalRestartCoors = CVector(14, 15, 16);
    CRestart::ExtraHospitalRestartRadius = 17.0f;
    CRestart::ExtraHospitalRestartHeading = 18.0f;
    CRestart::ExtraPoliceStationRestartCoors = CVector(19, 20, 21);
    CRestart::ExtraPoliceStationRestartRadius = 22.0f;
    CRestart::ExtraPoliceStationRestartHeading = 23.0f;
    CHECK(CRestart::Save());
    CHECK(g_buffer.size() == 2 + 40 + 2 + 20 + 1 + 12 + 1 + 1 + 12 + 4 + 4 +
                                 12 + 4 + 4);
    // Scramble, then Load (which Initialises first).
    CRestart::Initialise();
    CRestart::SetRespawnPointForDurationOfMission(CVector(99, 99, 99));
    g_readPos = 0;
    CHECK(CRestart::Load());
    CHECK(g_readPos == g_buffer.size());
    CHECK(CRestart::NumberOfHospitalRestarts == 2);
    CHECK(CRestart::NumberOfPoliceRestarts == 1);
    CHECK(CRestart::HospitalRestartPoints[1].z == 6.0f);
    CHECK(CRestart::HospitalRestartHeadings[0] == 1.5f);
    CHECK(CRestart::HospitalRestartWhenToUse[1] == 8);
    CHECK(CRestart::PoliceRestartPoints[0].x == 7.0f);
    CHECK(CRestart::PoliceRestartWhenToUse[0] == 9);
    CHECK(CRestart::bOverrideRestart == 1);
    CHECK(CRestart::OverridePosition.y == 11.0f);
    CHECK(CRestart::OverrideHeading == 0.0f); // not saved; Initialise
    CHECK(CRestart::bFadeInAfterNextDeath == 0);
    CHECK(CRestart::bFadeInAfterNextArrest == 1);
    CHECK(CRestart::ExtraHospitalRestartCoors.z == 16.0f);
    CHECK(CRestart::ExtraHospitalRestartRadius == 17.0f);
    CHECK(CRestart::ExtraHospitalRestartHeading == 18.0f);
    CHECK(CRestart::ExtraPoliceStationRestartCoors.x == 19.0f);
    CHECK(CRestart::ExtraPoliceStationRestartRadius == 22.0f);
    CHECK(CRestart::ExtraPoliceStationRestartHeading == 23.0f);
    CHECK(!CRestart::bOverrideRespawnBasePointForMission); // Initialise

    if (failures == 0)
        std::printf("test_restart: all checks passed\n");
    return failures ? 1 : 0;
}
