#include "Restart.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "../Core/GenericGameStorage.h" // _Save/_LoadDataToWorkBuffer
#include "../Core/Stats.h"              // CStats::GetStatValue
#include "../Core/Zones.h"              // CTheZones::GetLevelFromPosition

// Reimplemented from arm64 disassembly of the locked target build:
//   Initialise 0x3ECD00, AddHospitalRestartPoint 0x3ECDE0,
//   AddPoliceRestartPoint 0x3ECE38,
//   FindClosestHospitalRestartPoint 0x3ECE90,
//   FindClosestPoliceRestartPoint 0x3ED0B4,
//   OverrideNextRestart 0x3ED2D8, CancelOverrideRestart 0x3ED310,
//   SetRespawnPointForDurationOfMission 0x3ED320,
//   ClearRespawnPointForDurationOfMission 0x3ED344,
//   Save 0x57F5A8, Load 0x57F930 (SaveLoad/savegame_overlay.cpp).
// Externals (TERAMATI via PLT/GOT relocations): memset@LIBC,
// CStats::GetStatValue (0x4FADBC), CTheZones::GetLevelFromPosition
// (0x512498), CGenericGameStorage::_SaveDataToWorkBuffer (0x575490),
// _LoadDataFromWorkBuffer (0x575588), malloc/free@LIBC.
//
// Quirks kept (TERAMATI):
// - Initialise does NOT clear the WhenToUse arrays, the Extra*
//   coors/headings, or OverrideRespawnBasePointForMission.
// - Add*RestartPoint has no bounds check against the 10 entries.
// - FindClosest*: a pending Override wins over the mission base
//   point and leaves the mission flag set; the mission base point
//   replaces the search position (and is consumed) before the
//   Extra* radius test. The Extra* test is 2D (x/y only), needs
//   radius > 0 and distance < radius. The per-point gate is
//   CStats::GetStatValue(181) >= (float)WhenToUse[i], re-read for
//   every point. Distance is 3D; when the search position has a
//   nonzero level, points in a different level count 6x farther
//   (level re-read per point). Initial best distance differs:
//   hospital 10000000.0f (0x73EAF8), police 99999.9f (0x73B9D4).
//   No eligible point leaves *out/*heading untouched. NaN
//   comparisons fall through the original's b.ge/b.lt branches:
//   a NaN distance still updates the best point, a NaN stat still
//   passes the gate, a NaN Extra* distance still wins.
// - Save/Load omit OverrideHeading and both mission-base fields;
//   Load calls Initialise first (so OverrideHeading ends up 0 and
//   the mission flag cleared). Save copies each value through a
//   fresh malloc/free (inlined save helper), except the three
//   1-byte flags which are saved in place.

CVector CRestart::HospitalRestartPoints[10];
float CRestart::HospitalRestartHeadings[10];
int32 CRestart::HospitalRestartWhenToUse[10];
CVector CRestart::PoliceRestartPoints[10];
float CRestart::PoliceRestartHeadings[10];
int32 CRestart::PoliceRestartWhenToUse[10];
uint16 CRestart::NumberOfHospitalRestarts;
uint16 CRestart::NumberOfPoliceRestarts;
uint8 CRestart::bOverrideRestart;
CVector CRestart::OverridePosition;
float CRestart::OverrideHeading;
uint8 CRestart::bFadeInAfterNextDeath;
uint8 CRestart::bFadeInAfterNextArrest;
CVector CRestart::ExtraHospitalRestartCoors;
float CRestart::ExtraHospitalRestartRadius;
float CRestart::ExtraHospitalRestartHeading;
CVector CRestart::ExtraPoliceStationRestartCoors;
float CRestart::ExtraPoliceStationRestartRadius;
float CRestart::ExtraPoliceStationRestartHeading;
bool CRestart::bOverrideRespawnBasePointForMission;
CVector CRestart::OverrideRespawnBasePointForMission;

namespace {

void FindClosest(CVector pos, CVector* out, float* heading,
                 const CVector* points, const float* headings,
                 const int32* whenToUse, uint16 count,
                 const CVector& extraCoors, float extraRadius,
                 float extraHeading, float bestDistance) {
    if (CRestart::bOverrideRestart) {
        *out = CRestart::OverridePosition;
        *heading = CRestart::OverrideHeading;
        CRestart::bOverrideRestart = 0;
        return;
    }
    if (CRestart::bOverrideRespawnBasePointForMission) {
        CRestart::bOverrideRespawnBasePointForMission = false;
        pos = CRestart::OverrideRespawnBasePointForMission;
    }
    if (extraRadius > 0.0f) {
        const float dx = pos.x - extraCoors.x;
        const float dy = pos.y - extraCoors.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (!(distance >= extraRadius)) { // NaN wins (b.ge fall-through)
            *out = extraCoors;
            *heading = extraHeading;
            return;
        }
    }
    const eLevelName level = CTheZones::GetLevelFromPosition(&pos);
    int32 bestIndex = -1;
    for (uint16 i = 0; i < count; ++i) {
        if (CStats::GetStatValue(181) < static_cast<float>(whenToUse[i]))
            continue; // NaN stat passes (b.lt not taken)
        const float dx = pos.x - points[i].x;
        const float dy = pos.y - points[i].y;
        const float dz = pos.z - points[i].z;
        // fmadd order in the original: dz*dz + (dx*dx + dy*dy).
        float distance =
            std::sqrt(std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
        if (level != LEVEL_GENERIC &&
            CTheZones::GetLevelFromPosition(&points[i]) != level)
            distance *= 6.0f;
        if (!(distance >= bestDistance)) { // NaN updates (b.ge)
            bestIndex = i;
            bestDistance = distance;
        }
    }
    if (bestIndex >= 0) {
        *out = points[bestIndex];
        *heading = headings[bestIndex];
    }
}

template <typename T>
void SaveValue(const T& value) {
    void* copy = std::malloc(sizeof(T));
    *static_cast<T*>(copy) = value;
    CGenericGameStorage::_SaveDataToWorkBuffer(
        copy, static_cast<int32>(sizeof(T)));
    std::free(copy);
}

template <typename T>
void LoadValue(T& value) {
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &value, static_cast<int32>(sizeof(T)));
}

void SavePoints(const CVector* points, const float* headings,
                const int32* whenToUse, uint16 count) {
    SaveValue(count);
    for (uint16 i = 0; i < count; ++i) {
        SaveValue(points[i]);
        SaveValue(headings[i]);
        SaveValue(whenToUse[i]);
    }
}

void LoadPoints(CVector* points, float* headings, int32* whenToUse,
                uint16& count) {
    LoadValue(count);
    for (uint16 i = 0; i < count; ++i) {
        LoadValue(points[i]);
        LoadValue(headings[i]);
        LoadValue(whenToUse[i]);
    }
}

} // namespace

// 0x3ECD00. memset on the point arrays, plain zero stores elsewhere.
void CRestart::Initialise() {
    std::memset(static_cast<void*>(HospitalRestartPoints), 0, sizeof(HospitalRestartPoints));
    std::memset(HospitalRestartHeadings, 0, sizeof(HospitalRestartHeadings));
    std::memset(static_cast<void*>(PoliceRestartPoints), 0, sizeof(PoliceRestartPoints));
    bFadeInAfterNextDeath = 1;
    bFadeInAfterNextArrest = 1;
    std::memset(PoliceRestartHeadings, 0, sizeof(PoliceRestartHeadings));
    NumberOfHospitalRestarts = 0;
    NumberOfPoliceRestarts = 0;
    bOverrideRestart = 0;
    OverridePosition = CVector(0.0f, 0.0f, 0.0f);
    OverrideHeading = 0.0f;
    ExtraHospitalRestartRadius = 0.0f;
    ExtraPoliceStationRestartRadius = 0.0f;
    bOverrideRespawnBasePointForMission = false;
}

// 0x3ECDE0. No bounds check (see header).
void CRestart::AddHospitalRestartPoint(const CVector& pos, float heading,
                                       int32 whenToUse) {
    HospitalRestartPoints[NumberOfHospitalRestarts] = pos;
    HospitalRestartWhenToUse[NumberOfHospitalRestarts] = whenToUse;
    HospitalRestartHeadings[NumberOfHospitalRestarts] = heading;
    NumberOfHospitalRestarts++;
}

// 0x3ECE38. No bounds check (see header).
void CRestart::AddPoliceRestartPoint(const CVector& pos, float heading,
                                     int32 whenToUse) {
    PoliceRestartPoints[NumberOfPoliceRestarts] = pos;
    PoliceRestartWhenToUse[NumberOfPoliceRestarts] = whenToUse;
    PoliceRestartHeadings[NumberOfPoliceRestarts] = heading;
    NumberOfPoliceRestarts++;
}

// 0x3ECE90. Initial best distance 10000000.0f at 0x73EAF8.
void CRestart::FindClosestHospitalRestartPoint(CVector pos, CVector* out,
                                               float* heading) {
    FindClosest(pos, out, heading, HospitalRestartPoints,
                HospitalRestartHeadings, HospitalRestartWhenToUse,
                NumberOfHospitalRestarts, ExtraHospitalRestartCoors,
                ExtraHospitalRestartRadius, ExtraHospitalRestartHeading,
                10000000.0f);
}

// 0x3ED0B4. Initial best distance 99999.9f at 0x73B9D4 (asymmetric
// with the hospital value; TERAMATI float bits 0x47C34FF3).
void CRestart::FindClosestPoliceRestartPoint(CVector pos, CVector* out,
                                             float* heading) {
    FindClosest(pos, out, heading, PoliceRestartPoints,
                PoliceRestartHeadings, PoliceRestartWhenToUse,
                NumberOfPoliceRestarts, ExtraPoliceStationRestartCoors,
                ExtraPoliceStationRestartRadius,
                ExtraPoliceStationRestartHeading, 99999.9f);
}

// 0x3ED2D8.
void CRestart::OverrideNextRestart(const CVector& pos, float heading) {
    OverridePosition = pos;
    OverrideHeading = heading;
    bOverrideRestart = 1;
}

// 0x3ED310.
void CRestart::CancelOverrideRestart() { bOverrideRestart = 0; }

// 0x3ED320.
void CRestart::SetRespawnPointForDurationOfMission(CVector pos) {
    bOverrideRespawnBasePointForMission = true;
    OverrideRespawnBasePointForMission = pos;
}

// 0x3ED344.
void CRestart::ClearRespawnPointForDurationOfMission() {
    bOverrideRespawnBasePointForMission = false;
}

// 0x57F5A8.
bool CRestart::Save() {
    SavePoints(HospitalRestartPoints, HospitalRestartHeadings,
               HospitalRestartWhenToUse, NumberOfHospitalRestarts);
    SavePoints(PoliceRestartPoints, PoliceRestartHeadings,
               PoliceRestartWhenToUse, NumberOfPoliceRestarts);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bOverrideRestart, 1);
    SaveValue(OverridePosition);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bFadeInAfterNextDeath, 1);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bFadeInAfterNextArrest, 1);
    SaveValue(ExtraHospitalRestartCoors);
    SaveValue(ExtraHospitalRestartRadius);
    SaveValue(ExtraHospitalRestartHeading);
    SaveValue(ExtraPoliceStationRestartCoors);
    SaveValue(ExtraPoliceStationRestartRadius);
    SaveValue(ExtraPoliceStationRestartHeading);
    return true;
}

// 0x57F930. Initialise first, then read the Save layout back.
bool CRestart::Load() {
    Initialise();
    LoadPoints(HospitalRestartPoints, HospitalRestartHeadings,
               HospitalRestartWhenToUse, NumberOfHospitalRestarts);
    LoadPoints(PoliceRestartPoints, PoliceRestartHeadings,
               PoliceRestartWhenToUse, NumberOfPoliceRestarts);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&bOverrideRestart, 1);
    LoadValue(OverridePosition);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&bFadeInAfterNextDeath, 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&bFadeInAfterNextArrest, 1);
    LoadValue(ExtraHospitalRestartCoors);
    LoadValue(ExtraHospitalRestartRadius);
    LoadValue(ExtraHospitalRestartHeading);
    LoadValue(ExtraPoliceStationRestartCoors);
    LoadValue(ExtraPoliceStationRestartRadius);
    LoadValue(ExtraPoliceStationRestartHeading);
    return true;
}
